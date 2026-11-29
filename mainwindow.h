#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>

class FileParser;
class QThread;
class QLineEdit;
class QLabel;
class QProgressBar;
class QPushButton;
class QTableWidget;
class QPlainTextEdit;

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // Для автотеста/демонстрации: разобрать указанный файл.
    void parseFileForDemo(const QString &path);

signals:
    void startRequested(const QString &path);
    void stopRequested();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void chooseFile();
    void generateSample();
    void startParsing();
    void stopParsing();
    void onProgress(int percent, qint64 read, qint64 total);
    void onFinished(const QStringList &topWords, int totalWords);
    void onError(const QString &message);

private:
    void setupUi();
    void log(const QString &line);

    QLineEdit *m_pathEdit;
    QProgressBar *m_progress;
    QPushButton *m_browseBtn;
    QPushButton *m_sampleBtn;
    QPushButton *m_startBtn;
    QPushButton *m_stopBtn;
    QTableWidget *m_table;
    QPlainTextEdit *m_log;
    QLabel *m_status;

    QThread *m_thread;
    FileParser *m_parser;
    bool m_running;
};

#endif // MAINWINDOW_H
