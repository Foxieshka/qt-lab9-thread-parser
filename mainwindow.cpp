#include "mainwindow.h"

#include "fileparser.h"

#include <QCloseEvent>
#include <QDir>
#include <QPlainTextEdit>
#include <QTableWidgetItem>
#include <QDebug>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QTableWidget>
#include <QTextStream>
#include <QThread>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
    , m_pathEdit(nullptr)
    , m_progress(nullptr)
    , m_browseBtn(nullptr)
    , m_sampleBtn(nullptr)
    , m_startBtn(nullptr)
    , m_stopBtn(nullptr)
    , m_table(nullptr)
    , m_log(nullptr)
    , m_status(nullptr)
    , m_thread(nullptr)
    , m_parser(nullptr)
    , m_running(false)
{
    setupUi();

    // Рабочий объект + moveToThread: рекомендуемый способ в Qt.
    m_thread = new QThread(this);
    m_parser = new FileParser();          // без родителя: переедет в поток
    m_parser->moveToThread(m_thread);

    connect(this, &MainWindow::startRequested, m_parser, &FileParser::parseFile,
            Qt::QueuedConnection);
    connect(this, &MainWindow::stopRequested, m_parser, &FileParser::requestStop,
            Qt::QueuedConnection);
    connect(m_parser, &FileParser::progressChanged, this, &MainWindow::onProgress,
            Qt::QueuedConnection);        // GUI обновляет только главный поток
    connect(m_parser, &FileParser::finished, this, &MainWindow::onFinished,
            Qt::QueuedConnection);
    connect(m_parser, &FileParser::errorOccurred, this, &MainWindow::onError,
            Qt::QueuedConnection);
    connect(m_parser, &FileParser::finished, m_thread, &QThread::quit);
    connect(m_thread, &QThread::finished, m_parser, &QObject::deleteLater);

    m_thread->start();
    log(QStringLiteral("[INIT] рабочий поток запущен, GUI остаётся в главном потоке"));
}

MainWindow::~MainWindow()
{
    if (m_thread->isRunning()) {
        emit stopRequested();
        m_thread->quit();
        m_thread->wait(3000);
    }
    qDebug() << "[DESTROY] MainWindow";
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("Парсинг большого файла в фоне (QThread + moveToThread)"));
    resize(760, 620);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 14, 14, 14);
    root->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("<b>Частотный словарь большого файла</b>"), this);
    root->addWidget(title);

    auto *row = new QHBoxLayout();
    m_pathEdit = new QLineEdit(this);
    m_pathEdit->setPlaceholderText(QStringLiteral("путь к текстовому файлу"));
    m_browseBtn = new QPushButton(QStringLiteral("Обзор…"), this);
    m_sampleBtn = new QPushButton(QStringLiteral("Сгенерировать 20 МБ"), this);
    row->addWidget(m_pathEdit, 1);
    row->addWidget(m_browseBtn);
    row->addWidget(m_sampleBtn);
    root->addLayout(row);

    auto *row2 = new QHBoxLayout();
    m_startBtn = new QPushButton(QStringLiteral("Старт"), this);
    m_stopBtn = new QPushButton(QStringLiteral("Стоп"), this);
    m_stopBtn->setEnabled(false);
    row2->addWidget(m_startBtn);
    row2->addWidget(m_stopBtn);
    row2->addStretch();
    root->addLayout(row2);

    m_progress = new QProgressBar(this);
    m_progress->setRange(0, 100);
    m_progress->setValue(0);
    root->addWidget(m_progress);

    m_table = new QTableWidget(0, 2, this);
    m_table->setHorizontalHeaderLabels({QStringLiteral("Слово"), QStringLiteral("Частота")});
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    root->addWidget(m_table, 1);

    m_log = new QPlainTextEdit(this);
    m_log->setReadOnly(true);
    m_log->setMaximumBlockCount(200);
    root->addWidget(m_log, 1);

    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    root->addWidget(m_status);

    connect(m_browseBtn, &QPushButton::clicked, this, &MainWindow::chooseFile);
    connect(m_sampleBtn, &QPushButton::clicked, this, &MainWindow::generateSample);
    connect(m_startBtn, &QPushButton::clicked, this, &MainWindow::startParsing);
    connect(m_stopBtn, &QPushButton::clicked, this, &MainWindow::stopParsing);
}

void MainWindow::log(const QString &line)
{
    if (m_log)
        m_log->appendPlainText(line);
    qDebug().noquote() << line;
    if (m_status)
        m_status->setText(line);
}

void MainWindow::chooseFile()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Выбрать файл"));
    if (!path.isEmpty())
        m_pathEdit->setText(path);
}

void MainWindow::generateSample()
{
    const QString path = QDir::temp().filePath(QStringLiteral("lab9_sample_20mb.txt"));
    const QStringList words = {"apple", "green", "plant", "water", "light",
                               "leaf", "root", "flower", "soil", "sun"};
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        log(QStringLiteral("[ERROR] не удалось создать файл: %1").arg(f.errorString()));
        return;
    }
    QTextStream out(&f);
    QElapsedTimer t;
    t.start();
    const int target = 20 * 1024 * 1024;
    qint64 written = 0;
    int i = 0;
    while (written < target) {
        const QString line = QStringLiteral("%1 %2 %3 %4 %5 %6 %7 %8\n")
                                 .arg(words[i % 10], words[(i + 1) % 10],
                                      words[(i + 2) % 10], words[(i + 3) % 10],
                                      words[(i + 4) % 10], words[(i + 5) % 10],
                                      words[(i + 6) % 10], words[(i + 7) % 10]);
        out << line;
        written += line.size();
        ++i;
    }
    f.close();
    m_pathEdit->setText(path);
    log(QStringLiteral("[FILE] создан %1 за %2 мс").arg(path).arg(t.elapsed()));
}

void MainWindow::startParsing()
{
    if (m_running)
        return;
    const QString path = m_pathEdit->text().trimmed();
    if (path.isEmpty()) {
        log(QStringLiteral("[ERROR] путь к файлу не задан"));
        return;
    }
    m_running = true;
    m_startBtn->setEnabled(false);
    m_stopBtn->setEnabled(true);
    m_progress->setValue(0);
    m_table->setRowCount(0);
    log(QStringLiteral("[START] разбор файла: %1").arg(path));
    emit startRequested(path);            // сигнал уйдёт в поток парсера
}

void MainWindow::parseFileForDemo(const QString &path)
{
    m_pathEdit->setText(path);
    startParsing();
}

void MainWindow::stopParsing()
{
    emit stopRequested();
    m_stopBtn->setEnabled(false);
    log(QStringLiteral("[STOP] запрошена остановка"));
}

void MainWindow::onProgress(int percent, qint64 read, qint64 total)
{
    m_progress->setValue(percent);
    m_status->setText(QStringLiteral("Обработано %1 из %2 байт (%3 %)")
                          .arg(read).arg(total).arg(percent));
}

void MainWindow::onFinished(const QStringList &topWords, int totalWords)
{
    m_running = false;
    m_startBtn->setEnabled(true);
    m_stopBtn->setEnabled(false);
    m_progress->setValue(100);

    m_table->setRowCount(topWords.size());
    for (int i = 0; i < topWords.size(); ++i) {
        const QStringList parts = topWords[i].split(QStringLiteral(" — "));
        m_table->setItem(i, 0, new QTableWidgetItem(parts.value(0)));
        m_table->setItem(i, 1, new QTableWidgetItem(parts.value(1)));
    }
    log(QStringLiteral("[DONE] готово: слов в файле ~%1, топ-10 слов построен")
            .arg(totalWords));
}

void MainWindow::onError(const QString &message)
{
    m_running = false;
    m_startBtn->setEnabled(true);
    m_stopBtn->setEnabled(false);
    log(QStringLiteral("[ERROR] %1").arg(message));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_thread->isRunning()) {
        log(QStringLiteral("[CLOSE] останавливаем поток перед закрытием"));
        emit stopRequested();
        m_thread->quit();
        m_thread->wait(3000);
    }
    QWidget::closeEvent(event);
}


