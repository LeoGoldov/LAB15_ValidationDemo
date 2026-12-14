#ifndef MAINWINDOW_H
#define MAINWINDOW_H

// QList — для списка записей.
#include <QList>
// QWidget — базовый класс.
#include <QWidget>

class QLineEdit;
class QPushButton;
class QLabel;
class QListWidget;
class QVBoxLayout;
class QValidator;

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void addRecord();
    void removeRecord();
    void saveToFile();
    void openFromFile();
    void showSummary();
    void showLogPath();

private:
    struct Record
    {
        QString name;
        QString email;
        QString phone;
        QString code;
        int age = 0;
        double amount = 0.0;
    };

    void setupUi();
    void refreshList();
    bool collectForm(Record* record); // финальная проверка при отправке

    QLineEdit* m_nameEdit;
    QLineEdit* m_emailEdit;
    QLineEdit* m_phoneEdit;
    QLineEdit* m_codeEdit;
    QLineEdit* m_ageEdit;
    QLineEdit* m_amountEdit;

    QPushButton* m_addBtn;
    QPushButton* m_removeBtn;
    QPushButton* m_saveBtn;
    QPushButton* m_openBtn;
    QPushButton* m_summaryBtn;
    QPushButton* m_logBtn;

    QListWidget* m_list;
    QLabel* m_status;

    QList<Record> m_records;
};

#endif // MAINWINDOW_H