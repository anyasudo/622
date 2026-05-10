#include "shield.hpp"

Shield::Shield() : defenseFactor(0.0), factorIsNumber(true) {}

Shield::Shield(const QString& name, const QString& description,
               double defenseFactor, const QString& defenseType)
    : name(name), description(description),
    defenseFactor(defenseFactor), defenseType(defenseType), factorIsNumber(true) {}

QJsonObject Shield::toJson() const
{
    QJsonObject obj;
    obj["name"] = name;
    obj["description"] = description;
    obj["defenseFactor"] = defenseFactor;
    obj["defenseType"] = defenseType;
    return obj;
}

Shield Shield::fromJson(const QJsonObject& json)
{
    Shield s;
    s.name = json["name"].toString();
    s.description = json["description"].toString();
    s.defenseType = json["defenseType"].toString();

    QJsonValue factorValue = json["defenseFactor"];
    s.defenseFactorRaw = factorValue.toVariant().toString();

    if (factorValue.isDouble()) {
        s.defenseFactor = factorValue.toDouble();
        s.factorIsNumber = true;
    } else if (factorValue.isString()) {
        QString str = factorValue.toString();
        bool ok;
        double val = str.toDouble(&ok);
        if (ok) {
            s.defenseFactor = val;
            s.factorIsNumber = true;
        } else {
            s.defenseFactor = 0.0;
            s.factorIsNumber = false;
        }
    } else {
        s.defenseFactor = 0.0;
        s.factorIsNumber = false;
    }

    return s;
}

bool Shield::isValid() const
{
    if (name.isEmpty()) return false;
    if (description.isEmpty()) return false;
    if (!factorIsNumber) return false;
    if (defenseFactor < 0.0 || defenseFactor > 1.0) return false;
    if (defenseType.isEmpty()) return false;
    return true;
}

QString Shield::errorMessage() const
{
    QString errors;
    if (name.isEmpty()) errors += "Название не заполнено; ";
    if (description.isEmpty()) errors += "Описание не заполнено; ";
    if (!factorIsNumber) errors += "Коэффициент защиты не число; ";
    else if (defenseFactor < 0.0 || defenseFactor > 1.0) errors += "Коэффициент защиты вне диапазона 0-1; ";
    if (defenseType.isEmpty()) errors += "Тип защиты не заполнен; ";
    return errors;
}