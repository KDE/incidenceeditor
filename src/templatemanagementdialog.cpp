/*
    SPDX-FileCopyrightText: 2005 Till Adam <adam@kde.org>
    SPDX-FileCopyrightText: 2009 Allen Winter <winter@kde.org>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "templatemanagementdialog.h"

#include <KConfigGroup>
#include <KLocalizedString>
#include <KMessageBox>
#include <KSharedConfig>
#include <KStandardGuiItem>
#include <kconfig_version.h>

#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QInputDialog>
#include <QPushButton>
#include <QTimer>
#include <QUrlQuery>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;
using namespace IncidenceEditorNG;

TemplateManagementDialog::TemplateManagementDialog(QWidget *parent,
                                                   const QStringList &templates,
                                                   KCalendarCore::Incidence::IncidenceType incidenceType,
                                                   bool isDirty)
    : QDialog(parent)
    , m_templates(templates)
    , m_type(incidenceType)
    , m_isdirty(isDirty)
{
    switch (m_type) {
    case KCalendarCore::Incidence::TypeEvent:
        setWindowTitle(i18nc("@title:window", "Manage Event Templates"));
        break;
    case KCalendarCore::Incidence::TypeTodo:
        setWindowTitle(i18nc("@title:window", "Manage To-do Templates"));
        break;
    case KCalendarCore::Incidence::TypeJournal:
        setWindowTitle(i18nc("@title:window", "Manage Journal Templates"));
        break;
    case KCalendarCore::Incidence::TypeUnknown:
    case KCalendarCore::Incidence::TypeFreeBusy:
        Q_UNREACHABLE(); // cannot be edited
        break;
    }
    auto buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::Help, this);
    auto mainLayout = new QVBoxLayout(this);
    m_okButton = buttonBox->button(QDialogButtonBox::Ok);
    m_okButton->setEnabled(false);
    m_okButton->setDefault(true);
    m_okButton->setShortcut(Qt::CTRL | Qt::Key_Return);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &TemplateManagementDialog::reject);
    setObjectName("template_management_dialog"_L1);
    connect(buttonBox->button(QDialogButtonBox::Help), &QPushButton::clicked, this, &TemplateManagementDialog::slotHelp);
    auto widget = new QWidget(this);
    mainLayout->addWidget(widget);
    mainLayout->addWidget(buttonBox);

    widget->setObjectName("template_management_dialog_base"_L1);
    m_base.setupUi(widget);

    m_templates.sort();
    m_templatesSave = m_templates;
    m_base.m_listBox->addItems(m_templates);
    m_base.m_listBox->setSelectionMode(QAbstractItemView::SingleSelection);

    connect(m_base.m_buttonAdd, &QPushButton::clicked, this, &TemplateManagementDialog::slotAddTemplate);
    connect(m_base.m_buttonRemove, &QPushButton::clicked, this, &TemplateManagementDialog::slotRemoveTemplate);
    connect(m_base.m_buttonApply, &QPushButton::clicked, this, &TemplateManagementDialog::slotApplyTemplate);

    connect(m_base.m_listBox, &QListWidget::itemSelectionChanged, this, &TemplateManagementDialog::slotItemSelected);
    connect(m_base.m_listBox, &QListWidget::itemDoubleClicked, this, &TemplateManagementDialog::slotApplyTemplate);
    connect(m_okButton, &QPushButton::clicked, this, &TemplateManagementDialog::slotOk);
    // save dialog size on 'OK'
    connect(m_okButton, &QPushButton::clicked, this, &TemplateManagementDialog::slotSaveSize);

    m_base.m_buttonRemove->setEnabled(false);
    m_base.m_buttonApply->setEnabled(false);

    KConfigGroup const group(KSharedConfig::openStateConfig(), QLatin1StringView("IncidenceDialog"));
    const QSize size = group.readEntry("TemplateDialogSize", QSize(500, 400));
    if (size.isValid()) {
        resize(size);
    }
}

void TemplateManagementDialog::slotHelp()
{
    QUrl url = QUrl(u"help:/"_s).resolved(QUrl(u"korganizer/entering-data.html"_s));
    QUrlQuery query(url);
    query.addQueryItem(u"anchor"_s, u"entering-data-events-template-buttons"_s);
    url.setQuery(query);
    // launch khelpcenter, or a browser for URIs not handled by khelpcenter
    QDesktopServices::openUrl(url);
}

void TemplateManagementDialog::slotItemSelected()
{
    m_base.m_buttonRemove->setEnabled(true);
    m_base.m_buttonApply->setEnabled(true);
}

void TemplateManagementDialog::slotAddTemplate()
{
    bool ok;
    bool duplicate = false;
    QString text;
    switch (m_type) {
    case KCalendarCore::Incidence::TypeEvent:
        text = i18n("New Event Template");
        break;
    case KCalendarCore::Incidence::TypeTodo:
        text = i18n("New To-do Template");
        break;
    case KCalendarCore::Incidence::TypeJournal:
        text = i18n("New Journal Template");
        break;
    case KCalendarCore::Incidence::TypeUnknown:
    case KCalendarCore::Incidence::TypeFreeBusy:
        Q_UNREACHABLE(); // cannot be edited
        break;
    }
    const QString newTemplate =
        QInputDialog::getText(this, i18n("Template Name"), i18n("Please enter a name for the new template:"), QLineEdit::Normal, text, &ok);
    if (newTemplate.isEmpty() || !ok) {
        return;
    }

    if (m_templates.contains(newTemplate)) {
        int const rc = KMessageBox::warningContinueCancel(this,
                                                          i18n("A template with that name already exists, do you want to overwrite it?"),
                                                          i18nc("@title:window", "Duplicate Template Name"),
                                                          KStandardGuiItem::overwrite());
        if (rc == KMessageBox::Cancel) {
            QTimer::singleShot(0, this, &TemplateManagementDialog::slotAddTemplate);
            return;
        }
        duplicate = true;
    }

    if (!duplicate) {
        int const count = m_base.m_listBox->count();
        m_templates.append(newTemplate);
        m_templates.sort();
        m_base.m_listBox->addItem(newTemplate);
        QListWidgetItem *item = m_base.m_listBox->item(count);
        item->setSelected(true);
    }
    m_newTemplate = newTemplate;
    m_okButton->setEnabled(true);

    // From this point on we need to keep the original event around until the
    // user has closed the dialog, applying a template would make little sense
    // buttonBox->button(QDialogButtonBox::Apply)->setEnabled( false );
    // neither does adding it again
    m_base.m_buttonAdd->setEnabled(false);
}

void TemplateManagementDialog::slotRemoveTemplate()
{
    const QListWidgetItem *const item = m_base.m_listBox->selectedItems().first();
    if (!item) {
        return; // can't happen (TM)
    }

    int const rc = KMessageBox::warningContinueCancel(this,
                                                      i18n("Are you sure that you want to remove the template <b>%1</b>?", item->text()),
                                                      i18nc("@title:window", "Remove Template"),
                                                      KStandardGuiItem::remove());

    if (rc == KMessageBox::Cancel) {
        return;
    }

    int const current = m_base.m_listBox->row(item);

    m_templates.removeAll(item->text());
    delete m_base.m_listBox->takeItem(current);
    QListWidgetItem *newItem = m_base.m_listBox->item(qMax(current - 1, 0));
    if (newItem) {
        newItem->setSelected(true);
    }

    updateButtons();
}

void TemplateManagementDialog::updateButtons()
{
    m_base.m_buttonAdd->setEnabled(true);
    const bool isNotEmpty = m_base.m_listBox->count() != 0;
    m_base.m_buttonRemove->setEnabled(isNotEmpty);
    m_base.m_buttonApply->setEnabled(isNotEmpty);
    m_okButton->setEnabled(!(m_templates == m_templatesSave));
}

void TemplateManagementDialog::slotApplyTemplate()
{
    if (m_isdirty) {
        int const rc = KMessageBox::warningContinueCancel(
            this,
            i18nc("@info", "Applying the template will overwrite changes you made to this incidence. Are you sure that you want to apply the template?"),
            i18nc("@title:window", "Apply Template"),
            KStandardGuiItem::apply());

        if (rc == KMessageBox::Cancel) {
            return;
        }
    }

    // Once the user has applied the current template to the event,
    // it makes no sense to add it again
    m_base.m_buttonAdd->setEnabled(false);
    const QListWidgetItem *item = m_base.m_listBox->currentItem();
    if (item) {
        const QString &cur = item->text();
        if (!cur.isEmpty() && cur != m_newTemplate) {
            Q_EMIT loadTemplate(cur);
            slotOk();
        }
    }
}

void TemplateManagementDialog::slotOk()
{
    // failure is not an option *cough*
    if (!m_newTemplate.isEmpty()) {
        Q_EMIT saveTemplate(m_newTemplate);
    }
    Q_EMIT templatesChanged(m_templates);
    accept();
}

void TemplateManagementDialog::slotSaveSize()
{
    KConfigGroup group(KSharedConfig::openStateConfig(), QLatin1StringView("IncidenceDialog"));
    group.writeEntry("TemplateDialogSize", size());
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    group.syncNow();
#else
    group.sync();
#endif
}

#include "moc_templatemanagementdialog.cpp"
