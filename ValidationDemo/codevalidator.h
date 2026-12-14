#ifndef CODEVALIDATOR_H
#define CODEVALIDATOR_H

// QValidator — базовый класс для валидаторов ввода (ЛР15).
#include <QValidator>

// Код подразделения: две заглавные латинские буквы, дефис, четыре цифры.
// Сигналов, слотов и свойств класс не вводит, поэтому Q_OBJECT не нужен.
class CodeValidator : public QValidator
{
public:
    explicit CodeValidator(QObject* parent = nullptr);

    // validate() возвращает одно из трёх состояний: Invalid, Intermediate, Acceptable.
    State validate(QString& input, int& pos) const override;
};

#endif // CODEVALIDATOR_H