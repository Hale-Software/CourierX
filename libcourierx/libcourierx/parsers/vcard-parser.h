#pragma once

#include <QString>
#include <QVector>

#include "../models/contact-card.h"

// Minimal vCard (3.0/4.0) reader covering FN, ORG, EMAIL, and TEL. Does
// not handle photos, multiple ADR/NOTE fields, or vCard groups -- see
// TODOs in the .cpp.
namespace VCardParser {

QVector<ContactCard> parseContacts(const QString &vcfText);

} // namespace VCardParser
