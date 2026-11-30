// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// DBusVariantUtils::convertDbusArgument on values that came over a real bus,
// in each array shape a client can put on the wire. setSetting runs every
// value through it, and a trigger list that arrives empty clears the user's
// trigger while the call reports success.

#include <QDBusAbstractAdaptor>
#include <QDBusMetaType>
#include <QDBusVariant>
#include <QTest>

#include "core/utils/dbusvariantutils.h"
#include "helpers/BusPeer.h"

using PlasmaZones::TestHelpers::BusHost;
using PlasmaZones::TestHelpers::BusPeer;

namespace {
const QString kInterface = QStringLiteral("org.phosphor_works.Test.Convert");

class ConvertAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.phosphor_works.Test.Convert")
public:
    explicit ConvertAdaptor(QObject* parent)
        : QDBusAbstractAdaptor(parent)
    {
    }
    QVariant last;
public Q_SLOTS:
    void take(const QDBusVariant& value)
    {
        last = PlasmaZones::DBusVariantUtils::convertDbusArgument(value.variant());
    }
};

QVariantMap trigger(int modifier, int mouseButton)
{
    return {{QStringLiteral("modifier"), modifier}, {QStringLiteral("mouseButton"), mouseButton}};
}
} // namespace

class TestDbusVariantConvert : public QObject
{
    Q_OBJECT

private:
    QVariant send(const QVariant& payload)
    {
        BusHost host;
        auto* adaptor = new ConvertAdaptor(&host);
        BusPeer peer(&host, QStringLiteral("Convert"));
        if (!peer.ready()) {
            return QStringLiteral("no bus");
        }
        const QDBusMessage reply =
            peer.call(kInterface, QStringLiteral("take"), {QVariant::fromValue(QDBusVariant(payload))});
        if (reply.type() != QDBusMessage::ReplyMessage) {
            return QString(QStringLiteral("no reply: ") + reply.errorMessage());
        }
        return adaptor->last;
    }

    static void compareTriggers(const QVariant& got)
    {
        QCOMPARE(got.typeId(), QMetaType::QVariantList);
        const QVariantList list = got.toList();
        QCOMPARE(list.size(), 2);
        QCOMPARE(list.at(0).typeId(), QMetaType::QVariantMap);
        QCOMPARE(list.at(0).toMap().value(QStringLiteral("mouseButton")).toInt(), 8);
        QCOMPARE(list.at(1).toMap().value(QStringLiteral("modifier")).toInt(), 4);
    }

private Q_SLOTS:
    void initTestCase()
    {
        qDBusRegisterMetaType<QList<QVariantMap>>();
        qDBusRegisterMetaType<QMap<QString, int>>();
    }

    // av of a{sv}: what a Qt client sends for a QVariantList of maps.
    void variantArrayOfMaps()
    {
        compareTriggers(send(QVariantList{trigger(0, 8), trigger(4, 0)}));
    }

    // aa{sv}: what gdbus, busctl, Python and most typed clients send.
    void typedArrayOfMaps()
    {
        compareTriggers(send(QVariant::fromValue(QList<QVariantMap>{trigger(0, 8), trigger(4, 0)})));
    }

    // ai: a typed array of a basic type.
    void typedArrayOfInts()
    {
        const QVariant got = send(QVariant::fromValue(QList<int>{3, 5}));
        QCOMPARE(got.typeId(), QMetaType::QVariantList);
        QCOMPARE(got.toList(), (QVariantList{3, 5}));
    }

    // as stays a QStringList.
    void stringArray()
    {
        const QVariant got = send(QStringList{QStringLiteral("a"), QStringLiteral("b")});
        QCOMPARE(got.typeId(), QMetaType::QStringList);
        QCOMPARE(got.toStringList(), (QStringList{QStringLiteral("a"), QStringLiteral("b")}));
    }

    // a{si}: a typed dictionary that is not a{sv}.
    void typedMap()
    {
        const QMap<QString, int> sent{{QStringLiteral("a"), 1}, {QStringLiteral("b"), 2}};
        const QVariant got = send(QVariant::fromValue(sent));
        QCOMPARE(got.typeId(), QMetaType::QVariantMap);
        QCOMPARE(got.toMap(), (QVariantMap{{QStringLiteral("a"), 1}, {QStringLiteral("b"), 2}}));
    }

    // ay stays a QByteArray.
    void byteArray()
    {
        const QVariant got = send(QByteArray("xy"));
        QCOMPARE(got.typeId(), QMetaType::QByteArray);
        QCOMPARE(got.toByteArray(), QByteArray("xy"));
    }

    // A basic value comes through as itself.
    void basicValue()
    {
        const QVariant got = send(7);
        QCOMPARE(got.typeId(), QMetaType::Int);
        QCOMPARE(got.toInt(), 7);
    }

    // An empty typed array is an empty list, not an invalid value.
    void emptyTypedArray()
    {
        const QVariant got = send(QVariant::fromValue(QList<QVariantMap>{}));
        QCOMPARE(got.typeId(), QMetaType::QVariantList);
        QVERIFY(got.toList().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestDbusVariantConvert)
#include "test_dbus_variant_convert.moc"
