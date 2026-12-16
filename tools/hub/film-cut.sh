# (inside the ffmpeg container, in build/hub/film; film.sh runs it) each piece: its card, the screen twice as large in it, the title over the first two bars
# of the first, the end's card over the last four of the last; every song at one loudness (-14 LUFS); then all in one
set -e; i=0; : > list; n=$(grep -c '|' songs)
while IFS="|" read -r f name w sc warm bars st; do
  bar=$(cut -d" " -f1 $i/info); len=$(awk "BEGIN{printf \"%.4f\", $bar*$bars}"); v=v0; c=""; out=0.02
  [ $i = 0 ] && c=open && v=v1 && t0=0 && t1=$(awk "BEGIN{print $bar*2}")
  [ $i = $((n-1)) ] && c=end && v=v1 && t0=$(awk "BEGIN{print $bar*($bars-4)}") && t1=999 && out=1.8
  L=$(ffmpeg -nostdin -hide_banner -nostats -i $i/audio.wav -af ebur128 -f null - 2>&1 | grep "I:" | tail -1 | sed "s/.*I: *//; s/ LUFS.*//"); g=$(awk "BEGIN{printf \"%.2f\", -14-($L)}")
  ffmpeg -nostdin -hide_banner -loglevel error -y -loop 1 -framerate 30 -i card_$i.png -f rawvideo -pix_fmt rgb24 -s 240x240 -r 30 -i $i/frames.rgb -i $i/audio.wav ${c:+-loop 1 -framerate 30 -i card_$c.png} \
    -filter_complex "[1:v]scale=480:480:flags=neighbor[s];[0:v][s]overlay=24:124[v0]${c:+;[v0][3:v]overlay=enable=between(t\,$t0\,$t1)[v1]};[2:a]volume=${g}dB,alimiter=limit=0.79:level=0,afade=t=in:d=0.005,afade=t=out:st=$(awk "BEGIN{print $len-$out}"):d=$out[a]" \
    -map "[$v]" -map "[a]" -t $len -c:v libx264 -preset slow -crf 16 -pix_fmt yuv420p -r 30 -c:a pcm_s16le $i.mkv
  echo "file $i.mkv" >> list; echo "$name: $len s, $L LUFS, $g dB"; i=$((i+1))
done < songs
ffmpeg -nostdin -hide_banner -loglevel error -y -f concat -i list -c:v libx264 -preset slow -crf 21 -pix_fmt yuv420p -r 30 -c:a aac -b:a 192k -movflags +faststart ../tour.mp4
