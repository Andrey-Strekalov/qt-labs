#ifndef CODEVALIDATOR_H
#define CODEVALIDATOR_H

#include <QValidator>

// Код подразделения: две заглавные латинские буквы, дефис, четыре цифры.
// Сигналов, слотов и свойств класс не вводит, поэтому метаобъектный макрос не нужен.
class CodeValidator : public QValidator
{
public:
    explicit CodeValidator(QObject *parent = nullptr);

    State validate(QString &input, int &pos) const override;
};

#endif // CODEVALIDATOR_H
