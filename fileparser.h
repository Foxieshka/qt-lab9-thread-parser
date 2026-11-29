#ifndef FILEPARSER_H
#define FILEPARSER_H

#include <QAtomicInt>
#include <QHash>
#include <QMutex>
#include <QObject>
#include <QStringList>

// Рабочий объект: живёт в отдельном потоке (moveToThread), НЕ наследует QThread.
// Наружу общается только сигналами — прямой доступ к GUI из потока запрещён.
class FileParser : public QObject
{
    Q_OBJECT

public:
    explicit FileParser(QObject *parent = nullptr);

public slots:
    void parseFile(const QString &path);   // вызывается по сигналу из главного потока
    void requestStop();                    // кооперативная остановка

signals:
    void progressChanged(int percent, qint64 bytesRead, qint64 total);
    void finished(const QStringList &topWords, int totalWords);
    void errorOccurred(const QString &message);

private:
    void countChunk(const QString &text);

    QMutex m_mutex;                 // защищает m_counts между потоком и читателем
    QHash<QString, int> m_counts;
    QAtomicInt m_stop;              // флаг остановки: атомарный, без мьютекса
};

#endif // FILEPARSER_H
