#pragma once

#include <QString>
#include <QVector>

#include "../models/calendar-event.h"

// Minimal iCalendar (RFC 5545) reader focused on VEVENT blocks. Handles
// line unfolding and the handful of properties a basic event list needs
// (UID/SUMMARY/LOCATION/DESCRIPTION/DTSTART/DTEND). Does not attempt
// RRULE expansion, VTIMEZONE-aware conversion, or VALARM/attendee
// parsing -- see the TODOs in the .cpp.
namespace ICalendarParser {

QVector<CalendarEvent> parseEvents(const QString &icsText);

} // namespace ICalendarParser
