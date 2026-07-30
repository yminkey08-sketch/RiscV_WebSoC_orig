# RiscV_WebSoC programming script
# Run: vivado -mode batch -source program.tcl

set bitfile "/home/minkey/work/RiscV_WebSoC/build_RiscV_WebSoC_v0001_20260728_104342/RiscV_WebSoC_v0001_20260728_104342.bit"

open_hw
connect_hw_server

set targets [get_hw_targets -quiet]
puts "Targets found: [llength $targets]"
foreach t $targets { puts "  $t" }

if {[llength $targets] == 0} {
    puts "ERROR: No hardware found."
    puts "Try:"
    puts "  1. Check board is powered ON"
    puts "  2. Check USB cable is connected"
    puts "  3. Run: sudo chmod 666 /dev/bus/usb/*/*"
    puts "  4. Or unplug/replug the USB cable"
    disconnect_hw_server
    close_hw
    exit 1
}

open_hw_target [lindex $targets 0]
set devices [get_hw_devices -quiet]

foreach d $devices {
    puts "Device: $d"
    set_property PROGRAM.FILE $bitfile $d
    puts "Programming $d with $bitfile..."
    program_hw_devices $d
    puts "SUCCESS! Bitstream programmed."
}

close_hw_target [lindex $targets 0]
disconnect_hw_server
close_hw
