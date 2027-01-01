# Read-only; fed to 'sh -s' on the console over SSH. Nothing is stored there.
echo "kernel=$(uname -r)"
echo "uptime=$(cut -d. -f1 /proc/uptime)"
for n in /sys/class/net/*; do i=${n##*/}; [ "$i" = lo ] || echo "net=$i:$(cat $n/operstate):$(cat $n/statistics/rx_errors)/$(cat $n/statistics/tx_errors)"; done
netstat -lnt 2>/dev/null | awk 'NR>2{n=split($4,a,":");print "port=" a[n]}' | sort -u
emu=0; for p in /proc/1/root/../proc/[0-9]* /proc/[0-9]*; do case "$(cat $p/comm 2>/dev/null)" in amiberry*) emu=1;; esac; done; echo "emulator=$emu"
for d in /sys/bus/usb/devices/*; do [ -r $d/idVendor ] || continue; v=$(cat $d/idVendor):$(cat $d/idProduct); case $v in 1d6b:*) continue;; esac
  dr=""; for x in $d/*:*; do [ -d $x ] && { l=$(readlink $x/driver); dr="$dr${l##*/},"; }; done; echo "usb=$v:${dr%,}"; done
