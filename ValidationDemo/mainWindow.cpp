#include "mainwindow.h"
#include "logger.h"
#include "codevalidator.h"
#include "statistics.h"

// --- Заголовки Qt ---
#include <QLineEdit>          // Поля ввода.
#include <QPushButton>        // Кнопки.
#include <QLabel>             // Метка статуса.
#include <QListWidget>        // Список записей.
#include <QFormLayout>        // Форма ввода.
#include <QHBoxLayout>        // Горизонтальная компоновка.
#include <QVBoxLayout>        // Вертикальная компоновка.
#include <QIntValidator>      // Валидатор целых чисел (ЛР15).
#include <QDoubleValidator>   // Валидатор вещественных чисел (ЛР15).
#include <QRegularExpression> // Регулярные выражения (ЛР15).
#include <QRegularExpressionValidator> // Валидатор по регулярному выражению (ЛР15).
#include <QMessageBox>        // Сообщения.
#include <QFileDialog>        // Диалог выбора файла.
#include <QStandardPaths>     // Путь к AppData.
#include <QDir>               // Работа с каталогами.
#include <QFile>              // Файл.
#include <QJsonDocument>      // Сериализация (ЛР14).
#include <QJsonArray>         // Массив JSON.
#include <QJsonObject>        // Объект JSON.
#include <QCloseEvent>        // Событие закрытия.
#include <QDebug>             // Отладка.

MainWindow::MainWindow(QWidget* parent) : QWidget(parent)
{
    // ЛР15: Установка журнала ДО создания окна — чтобы поймать ранние сообщения.
    QString error;
    const QString logDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/logs";
    if (!Logger::install(logDir, &error)) {
        qWarning() << "Не удалось установить журнал:" << error;
    }
    qInfo() << "Приложение запущено. Журнал:" << Logger::filePath();

    setupUi();
}

MainWindow::~MainWindow()
{
    // ЛР15: Возврат к обработчику по умолчанию.
    Logger::shutdown();
}

void MainWindow::setupUi()
{
    setWindowTitle("ValidationDemo (ЛР15)");
    resize(700, 600);

    auto* root = new QVBoxLayout(this);

    // --- Форма с валидаторами (ЛР15) ---
    auto* form = new QFormLayout();

    // 1. Имя: любое непустое (финальная проверка при отправке).
    m_nameEdit = new QLineEdit(this);
    form->addRow("Имя:", m_nameEdit);

    // 2. Email: регулярное выражение (ЛР15).
    m_emailEdit = new QLineEdit(this);
    auto* emailValidator = new QRegularExpressionValidator(
        QRegularExpression(R"(^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$)"), this);
    m_emailEdit->setValidator(emailValidator);
    form->addRow("Email:", m_emailEdit);

    // 3. Телефон: только цифры и знаки +, -, пробел (ЛР15).
    m_phoneEdit = new QLineEdit(this);
    auto* phoneValidator = new QRegularExpressionValidator(
        QRegularExpression(R"(^\+?[0-9\s\-]{7,15}$)"), this);
    m_phoneEdit->setValidator(phoneValidator);
    form->addRow("Телефон:", m_phoneEdit);

    // 4. Код подразделения: свой валидатор (ЛР15).
    m_codeEdit = new QLineEdit(this);
    m_codeEdit->setValidator(new CodeValidator(this));
    m_codeEdit->setPlaceholderText("AA-1234");
    form->addRow("Код:", m_codeEdit);

    // 5. Возраст: целое число 18–120 (ЛР15).
    m_ageEdit = new QLineEdit(this);
    m_ageEdit->setValidator(new QIntValidator(18, 120, this));
    form->addRow("Возраст:", m_ageEdit);

    // 6. Сумма: вещественное число 0.01–1000000 (ЛР15).
    m_amountEdit = new QLineEdit(this);
    auto* amountValidator = new QDoubleValidator(0.01, 1000000.0, 2, this);
    amountValidator->setNotation(QDoubleValidator::StandardNotation);
    m_amountEdit->setValidator(amountValidator);
    form->addRow("Сумма:", m_amountEdit);

    root->addLayout(form);

    // --- Кнопки ---
    auto* btnRow = new QHBoxLayout();
    m_addBtn = new QPushButton("Добавить", this);
    m_removeBtn = new QPushButton("Удалить", this);
    m_saveBtn = new QPushButton("Сохранить", this);
    m_openBtn = new QPushButton("Открыть", this);
    m_summaryBtn = new QPushButton("Сводка", this);
    m_logBtn = new QPushButton("Путь к журналу", this);

    btnRow->addWidget(m_addBtn);
    btnRow->addWidget(m_removeBtn);
    btnRow->addWidget(m_saveBtn);
    btnRow->addWidget(m_openBtn);
    btnRow->addWidget(m_summaryBtn);
    btnRow->addWidget(m_logBtn);
    root->addLayout(btnRow);

    // --- Список записей ---
    m_list = new QListWidget(this);
    root->addWidget(m_list, 1);

    // --- Статус ---
    m_status = new QLabel("Готово", this);
    root->addWidget(m_status);

    // Подключения (ЛР3: лямбды).
    connect(m_addBtn, &QPushButton::clicked, this, &MainWindow::addRecord);
    connect(m_removeBtn, &QPushButton::clicked, this, &MainWindow::removeRecord);
    connect(m_saveBtn, &QPushButton::clicked, this, &MainWindow::saveToFile);
    connect(m_openBtn, &QPushButton::clicked, this, &MainWindow::openFromFile);
    connect(m_summaryBtn, &QPushButton::clicked, this, &MainWindow::showSummary);
    connect(m_logBtn, &QPushButton::clicked, this, &MainWindow::showLogPath);

    // ЛР15: сигнал отклонённого ввода — в журнал.
    connect(m_codeEdit, &QLineEdit::textEdited, this, [this](const QString& text) {
        int pos = 0;
        QString copy = text;
        if (m_codeEdit->validator()->validate(copy, pos) == QValidator::Invalid) {
            qWarning() << "Ввод отклонён: код" << text;
        }
        });
}

void MainWindow::refreshList()
{
    m_list->clear();
    for (const auto& r : m_records) {
        m_list->addItem(QString("%1 | %2 | %3 | %4 | %5 | %6")
            .arg(r.name, r.email, r.phone, r.code)
            .arg(r.age).arg(r.amount));
    }
    m_status->setText(QString("Записей: %1").arg(m_records.size()));
}

bool MainWindow::collectForm(Record* record)
{
    // ЛР15: Финальная проверка при отправке (валидатор не гарантирует содержимое).
    QString error;

    if (m_nameEdit->text().trimmed().isEmpty()) {
        qWarning() << "Отказ: пустое имя";
        m_status->setText("Имя не может быть пустым");
        return false;
    }
    if (!m_emailEdit->hasAcceptableInput()) {
        qWarning() << "Отказ: неверный email";
        m_status->setText("Неверный email");
        return false;
    }
    if (!m_phoneEdit->hasAcceptableInput()) {
        qWarning() << "Отказ: неверный телефон";
        m_status->setText("Неверный телефон");
        return false;
    }
    if (!m_codeEdit->hasAcceptableInput()) {
        qWarning() << "Отказ: неверный код";
        m_status->setText("Неверный код (нужно AA-1234)");
        return false;
    }
    if (!m_ageEdit->hasAcceptableInput()) {
        qWarning() << "Отказ: неверный возраст";
        m_status->setText("Возраст должен быть 18–120");
        return false;
    }
    if (!m_amountEdit->hasAcceptableInput()) {
        qWarning() << "Отказ: неверная сумма";
        m_status->setText("Сумма должна быть 0.01–1000000");
        return false;
    }

    record->name = m_nameEdit->text().trimmed();
    record->email = m_emailEdit->text().trimmed();
    record->phone = m_phoneEdit->text().trimmed();
    record->code = m_codeEdit->text().trimmed();
    record->age = m_ageEdit->text().toInt();
    record->amount = m_amountEdit->text().replace(',', '.').toDouble();
    return true;
}

void MainWindow::addRecord()
{
    Record r;
    if (!collectForm(&r))
        return;

    m_records.append(r);
    refreshList();

    // ЛР15: логируем действие пользователя.
    qInfo() << "Добавлена запись:" << r.name << r.email;

    m_nameEdit->clear();
    m_emailEdit->clear();
    m_phoneEdit->clear();
    m_codeEdit->clear();
    m_ageEdit->clear();
    m_amountEdit->clear();
}

void MainWindow::removeRecord()
{
    const int row = m_list->currentRow();
    if (row < 0 || row >= m_records.size())
        return;

    qInfo() << "Удалена запись:" << m_records[row].name;
    m_records.removeAt(row);
    refreshList();
}

void MainWindow::saveToFile()
{
    if (m_records.isEmpty()) {
        m_status->setText("Нечего сохранять");
        return;
    }

    const QString path = QFileDialog::getSaveFileName(this, "Сохранить", "",
        "JSON (*.json)");
    if (path.isEmpty())
        return;

    QJsonArray array;
    for (const auto& r : m_records) {
        QJsonObject obj;
        obj["name"] = r.name;
        obj["email"] = r.email;
        obj["phone"] = r.phone;
        obj["code"] = r.code;
        obj["age"] = r.age;
        obj["amount"] = r.amount;
        array.append(obj);
    }
    QJsonObject root;
    root["formatVersion"] = 1;
    root["records"] = array;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        qCritical() << "Не удалось сохранить файл:" << file.errorString();
        m_status->setText("Ошибка сохранения");
        return;
    }
    file.write(QJsonDocument(root).toJson());
    file.close();

    qInfo() << "Сохранено записей:" << m_records.size() << "→" << path;
    m_status->setText(QString("Сохранено: %1 записей").arg(m_records.size()));
}

void MainWindow::openFromFile()
{
    const QString path = QFileDialog::getOpenFileName(this, "Открыть", "",
        "JSON (*.json)");
    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        qCritical() << "Не удалось открыть файл:" << file.errorString();
        return;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    if (!doc.isObject()) {
        qCritical() << "Файл повреждён: не JSON-объект";
        return;
    }

    const QJsonArray array = doc.object().value("records").toArray();
    m_records.clear();
    for (const auto& val : array) {
        const QJsonObject obj = val.toObject();
        Record r;
        r.name = obj["name"].toString();
        r.email = obj["email"].toString();
        r.phone = obj["phone"].toString();
        r.code = obj["code"].toString();
        r.age = obj["age"].toInt();
        r.amount = obj["amount"].toDouble();
        m_records.append(r);
    }
    refreshList();
    qInfo() << "Загружено записей:" << m_records.size();
}

void MainWindow::showSummary()
{
    if (m_records.isEmpty()) {
        m_status->setText("Нет записей для сводки");
        return;
    }

    // Собираем список сумм и передаём в Statistics (ЛР15: Q_ASSERT внутри).
    QList<double> values;
    for (const auto& r : m_records)
        values.append(r.amount);

    Summary summary;
    QString error;
    if (!Statistics::summarize(values, &summary, &error)) {
        qWarning() << "Сводка не посчитана:" << error;
        m_status->setText(error);
        return;
    }

    m_status->setText(QString("Сводка: %1 записей, сумма %2, среднее %3, мин %4, макс %5")
        .arg(summary.count)
        .arg(summary.total, 0, 'f', 2)
        .arg(summary.average, 0, 'f', 2)
        .arg(summary.minimum, 0, 'f', 2)
        .arg(summary.maximum, 0, 'f', 2));
    qInfo() << "Сводка показана:" << summary.count << "записей, сумма" << summary.total;
}

void MainWindow::showLogPath()
{
    QMessageBox::information(this, "Журнал",
        QString("Путь к журналу:\n%1").arg(Logger::filePath()));
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    qInfo() << "Приложение закрывается";
    QWidget::closeEvent(event);
}