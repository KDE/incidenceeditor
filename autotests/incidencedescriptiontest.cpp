/*
    SPDX-FileCopyrightText: 2026 Malte Zilinski <malte@zilinski.eu>
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "incidencedialog.h"
#include "incidenceeditor.h"

#include <Akonadi/Item>
#include <KCalendarCore/Event>
#include <KPIMTextEdit/RichTextComposer>
#include <KPIMTextEdit/RichTextComposerWidget>
#include <QLabel>
#include <QLineEdit>
#include <QTest>
#include <QTimeZone>

using namespace IncidenceEditorNG;
using namespace Qt::Literals::StringLiterals;

class IncidenceDescriptionTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void saveDescription_data()
    {
        QTest::addColumn<bool>("rich");
        QTest::addColumn<bool>("edit");
        QTest::addColumn<bool>("toggleFormat");
        QTest::newRow("keep HTML") << true << false << false;
        QTest::newRow("edit HTML") << true << true << false;
        QTest::newRow("keep plain text") << false << false << false;
        QTest::newRow("edit plain text") << false << true << false;
        QTest::newRow("switch to plain text") << true << false << true;
        QTest::newRow("switch to HTML") << false << false << true;
    }

    void saveDescription()
    {
        QFETCH(bool, rich);
        QFETCH(bool, edit);
        QFETCH(bool, toggleFormat);
        const auto event = KCalendarCore::Event::Ptr::create();
        event->setSummary(u"Original title"_s);
        event->setDtStart(QDateTime(QDate(2027, 1, 4), QTime(10, 0), QTimeZone::utc()));
        event->setDtEnd(event->dtStart().addSecs(3600));
        const auto description = rich ? u"<p>Agenda</p><!-- meeting metadata --><a href='https://example.org'>Join</a>"_s : u"Agenda\r\nJoin"_s;
        event->setDescription(description, rich);
        Akonadi::Item item;
        item.setPayload<KCalendarCore::Event::Ptr>(event);
        IncidenceDialog dialog;
        dialog.load(item);

        const auto editor = dialog.findChild<IncidenceEditor *>();
        const auto summary = dialog.findChild<QLineEdit *>(u"mSummaryEdit"_s);
        const auto descriptionEdit = dialog.findChild<KPIMTextEdit::RichTextComposerWidget *>(u"mDescriptionEdit"_s);
        QVERIFY(editor);
        QVERIFY(summary);
        QVERIFY(descriptionEdit);
        summary->setText(u"Renamed"_s);
        if (toggleFormat) {
            const auto format = dialog.findChild<QLabel *>(u"mRichTextLabel"_s);
            QVERIFY(format);
            Q_EMIT format->linkActivated(u"show"_s);
        } else if (edit) {
            descriptionEdit->richTextComposer()->insertPlainText(u"Added"_s);
        }

        // Saving to a fresh incidence, as when saving a template, must also work.
        const auto saved = KCalendarCore::Event::Ptr::create();
        editor->save(saved);
        QCOMPARE(saved->summary(), u"Renamed"_s);
        QCOMPARE(saved->descriptionIsRich(), toggleFormat ? !rich : rich);
        if (toggleFormat) {
            QVERIFY(saved->description().contains(u"Agenda"_s));
        } else if (edit) {
            QVERIFY(saved->description().contains(u"Added"_s));
        } else {
            QCOMPARE(saved->description(), description);
        }
    }
};

QTEST_MAIN(IncidenceDescriptionTest)
#include "incidencedescriptiontest.moc"
