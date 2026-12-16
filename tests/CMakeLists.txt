# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
set(EXECUTABLE_OUTPUT_PATH ${CMAKE_CURRENT_BINARY_DIR})

add_executable(resourcemanagement_gui resourcemanagment_gui.cpp)
target_link_libraries(
    resourcemanagement_gui
    Qt::Core
    Qt::Gui
    Qt::Widgets
    KPim6::IncidenceEditor
    KPim6::LdapCore
    KPim6::CalendarSupport
    KPim6::EventViews
)

add_executable(individualmaildialog_test individualmaildialog_test.cpp)
target_link_libraries(individualmaildialog_test KPim6::IncidenceEditor)
