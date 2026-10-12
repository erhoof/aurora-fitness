// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusVariant>
#include <QStringList>

struct ServiceProperty { QString name; QDBusVariant value; };
typedef QList<ServiceProperty> ServiceProperties;
struct ServiceCommand { QString path; QStringList arguments; bool ignoreFailure; };
typedef QList<ServiceCommand> ServiceCommands;
struct AuxiliaryService { QString name; ServiceProperties properties; };
typedef QList<AuxiliaryService> AuxiliaryServices;
Q_DECLARE_METATYPE(ServiceProperty)
Q_DECLARE_METATYPE(ServiceProperties)
Q_DECLARE_METATYPE(ServiceCommand)
Q_DECLARE_METATYPE(ServiceCommands)
Q_DECLARE_METATYPE(AuxiliaryService)
Q_DECLARE_METATYPE(AuxiliaryServices)

inline QDBusArgument &operator<<(QDBusArgument &a, const ServiceProperty &p)
{ a.beginStructure(); a << p.name << p.value; a.endStructure(); return a; }
inline const QDBusArgument &operator>>(const QDBusArgument &a, ServiceProperty &p)
{ a.beginStructure(); a >> p.name >> p.value; a.endStructure(); return a; }
inline QDBusArgument &operator<<(QDBusArgument &a, const ServiceCommand &c)
{ a.beginStructure(); a << c.path << c.arguments << c.ignoreFailure; a.endStructure(); return a; }
inline const QDBusArgument &operator>>(const QDBusArgument &a, ServiceCommand &c)
{ a.beginStructure(); a >> c.path >> c.arguments >> c.ignoreFailure; a.endStructure(); return a; }
inline QDBusArgument &operator<<(QDBusArgument &a, const AuxiliaryService &s)
{ a.beginStructure(); a << s.name << s.properties; a.endStructure(); return a; }
inline const QDBusArgument &operator>>(const QDBusArgument &a, AuxiliaryService &s)
{ a.beginStructure(); a >> s.name >> s.properties; a.endStructure(); return a; }

// AppLaunch allows systemd to run our installer outside the GUI sandbox.
// A new GUI sandbox must be created after the persistent directory exists.
inline QDBusMessage startServiceBootstrap()
{
    qDBusRegisterMetaType<ServiceProperty>();
    qDBusRegisterMetaType<ServiceProperties>();
    qDBusRegisterMetaType<ServiceCommand>();
    qDBusRegisterMetaType<ServiceCommands>();
    qDBusRegisterMetaType<AuxiliaryService>();
    qDBusRegisterMetaType<AuxiliaryServices>();
    const QDBusConnection bus = QDBusConnection::sessionBus();
    const QString binary = QStringLiteral("/usr/bin/ru.nighteugene.aurorafitness");
    ServiceCommands commands;
    commands << ServiceCommand{binary, QStringList{binary, QStringLiteral("--install-service"),
                               QStringLiteral("--relaunch-gui"), bus.baseService()}, false};
    ServiceProperties properties;
    properties << ServiceProperty{QStringLiteral("Description"), QDBusVariant(QStringLiteral("Aurora Fitness: initial service setup"))}
               << ServiceProperty{QStringLiteral("Type"), QDBusVariant(QStringLiteral("oneshot"))}
               << ServiceProperty{QStringLiteral("TimeoutStartUSec"), QDBusVariant(QVariant::fromValue(qulonglong(150000000)))}
               << ServiceProperty{QStringLiteral("ExecStart"), QDBusVariant(QVariant::fromValue(commands))};
    QString suffix = bus.baseService();
    suffix.replace(QLatin1Char(':'), QLatin1Char('_'));
    suffix.replace(QLatin1Char('.'), QLatin1Char('_'));
    QDBusMessage message = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.systemd1"),
            QStringLiteral("/org/freedesktop/systemd1"), QStringLiteral("org.freedesktop.systemd1.Manager"),
            QStringLiteral("StartTransientUnit"));
    message.setArguments(QVariantList{QStringLiteral("ru.nighteugene.aurorafitness-setup%1.service").arg(suffix),
                         QStringLiteral("fail"), QVariant::fromValue(properties),
                         QVariant::fromValue(AuxiliaryServices{})});
    return bus.call(message, QDBus::Block, 15000);
}
