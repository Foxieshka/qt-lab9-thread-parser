#include "fileparser.h"

#include <QDebug>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QThread>

FileParser::FileParser(QObject *parent)
    : QObject(parent)
{
    qDebug() << "[PARSER] создан в потоке" << QThread::currentThread();
}

void FileParser::requestStop()
{
    m_stop.storeRelease(1);
    qDebug() << "[PARSER] запрошена остановка";
}

void FileParser::countChunk(const QString &text)
{
    static const QRegularExpression sep(QStringLiteral("[^\\p{L}\\p{N}]+"));
    const QStringList words = text.split(sep, Qt::SkipEmptyParts);

    QMutexLocker locker(&m_mutex);      // общие данные защищены мьютексом
    for (const QString &w : words) {
        const QString key = w.toLower();
        if (!key.isEmpty())
            ++m_counts[key];
    }
}

void FileParser::parseFile(const QString &path)
{
    m_stop.storeRelease(0);
    qDebug() << "[PARSER] старт в потоке" << QThread::currentThread()
             << "файл:" << path;

    QFile file(path);
    if (!file.exists()) {
        emit errorOccurred(QStringLiteral("Файл не найден: %1").arg(path));
        return;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        emit errorOccurred(QStringLiteral("Нет доступа к файлу: %1")
                               .arg(file.errorString()));
        return;
    }

    const qint64 total = file.size();
    if (total <= 0) {
        emit errorOccurred(QStringLiteral("Файл пуст"));
        return;
    }

    {
        QMutexLocker locker(&m_mutex);
        m_counts.clear();
    }

    QElapsedTimer timer;
    timer.start();

    qint64 read = 0;
    int lastPercent = -1;
    int totalWords = 0;
    const qint64 chunkSize = 256 * 1024;

    while (!file.atEnd()) {
        if (m_stop.loadAcquire())
            break;
        const QByteArray chunk = file.read(chunkSize);
        read += chunk.size();
        countChunk(QString::fromUtf8(chunk));
        totalWords += chunk.count(' ') + chunk.count('\n');

        const int percent = int(read * 100 / total);
        if (percent != lastPercent) {
            lastPercent = percent;
            emit progressChanged(percent, read, total);
        }
    }
    file.close();

    // Топ-10 слов: считаем под мьютексом, чтобы не поймать гонку.
    QStringList top;
    {
        QMutexLocker locker(&m_mutex);
        QList<QPair<int, QString>> pairs;
        pairs.reserve(m_counts.size());
        for (auto it = m_counts.cbegin(); it != m_counts.cend(); ++it)
            pairs.append({it.value(), it.key()});
        std::sort(pairs.begin(), pairs.end(), [](const auto &a, const auto &b) {
            return a.first > b.first;
        });
        for (int i = 0; i < pairs.size() && i < 10; ++i)
            top << QStringLiteral("%1 — %2").arg(pairs[i].second).arg(pairs[i].first);
    }

    qDebug() << "[PARSER] готово за" << timer.elapsed() << "мс, уникальных слов:"
             << m_counts.size();
    emit finished(top, totalWords);
}
