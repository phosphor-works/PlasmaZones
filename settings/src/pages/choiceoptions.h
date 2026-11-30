// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <PhosphorConfig/Schema.h>

#include <QString>
#include <QVariantList>
#include <QVector>

namespace PlasmaZones {

/// The options that the picker of the key (@p group, @p key) offers, as
/// `[{ text, value }, ...]` in the order of @p choices: a WideComboBox model
/// with textRole "text" and valueRole "value". The values are the schema's
/// @p choices, filtered by SettingsValueLabels::uiChoiceSubset, and the words
/// come from the label table, so a picker cannot drift from its key. An empty
/// list, with a warning, for a key with no choices or with no offered choice.
///
/// SettingsController::valueOptions and ConfigPage::options both call it.
QVariantList choiceOptions(const QString& group, const QString& key, const QVector<PhosphorConfig::ChoiceDef>& choices);

} // namespace PlasmaZones
