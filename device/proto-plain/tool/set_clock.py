#!/usr/bin/env python3
"""Give the device this computer's time. Usage: set_clock.py [port]"""
import sys, time
import serial

PORT = ('/dev/serial/by-id/usb-Espressif_USB_JTAG_serial_debug_unit_'
        'F4:12:FA:59:DD:58-if00')
s = serial.Serial()
s.port = sys.argv[1] if len(sys.argv) > 1 else PORT
s.baudrate, s.timeout, s.dtr, s.rts = 115200, 3, False, False
s.open()
time.sleep(4)
s.reset_input_buffer()
now = int(time.time())
s.write(b'T%d %d\n' % (now, time.localtime(now).tm_gmtoff // 60))
for _ in range(5):
    line = s.readline().decode(errors='replace').strip()
    print(line or 'no reply')
    if line in ('CLOCK', ''):
        break
