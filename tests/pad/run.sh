# bash run.sh EXE   (ticket) three starts of the test build with a pretend controller
E=$1; D=~/uns-roms/pad/d; rm -rf ~/uns-roms/pad/d ~/uns-roms/pad/o; mkdir -p $D ~/uns-roms/pad/o; cp ~/uns-roms/boot/test.ini $D/config.ini
cd ~/uns-roms/pad
for s in one two three; do
 PAD_SCRIPT=$PWD/$s.txt PAD_OUT=$PWD/o SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy timeout 240 nice -n 15 taskset -c 7 $E --no-launcher --data-dir $D --config $D/config.ini --rom ~/uns-roms/"U.N. Squadron (USA).sfc" > $s.log 2>&1; echo "$s exit $?"
 python3 chk.py $s; cp $D/config.ini o/config_$s.ini
done
