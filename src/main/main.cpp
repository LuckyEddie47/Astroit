// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#include "Application.h"

int main(int argc, char *argv[])
{
    ObservatoryMonitor::Application app(argc, argv);
    return app.exec();
}
