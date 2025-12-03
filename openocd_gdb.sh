#!/bin/bash
# Скрипт для запуска OpenOCD для отладки iMX8MM
# Usage: ./openocd_gdb.sh

echo "Starting OpenOCD for i.MX8M Mini..."
echo "GDB port: 3333"
echo "Telnet port: 4444"
echo "TCL port: 6666"
echo ""

# Запуск OpenOCD с конфигурацией для iMX8MM
openocd -f openocd_imx8mm.cfg
