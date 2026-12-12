#!/bin/bash
set -eo pipefail
./film 1920 8 movie | ffmpeg -nostdin -hide_banner -v warning -f rawvideo -pix_fmt rgb24 -s 1920x1080 -framerate 30 -i pipe:0 -i audio/room.wav -map 0:v:0 -map 1:a:0 -vf "scale=out_color_matrix=bt709:out_range=tv:flags=accurate_rnd+full_chroma_int,format=yuv420p" -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:v libx264 -preset fast -crf 15 -maxrate 28M -bufsize 42M -threads 5 -profile:v high -level:v 4.1 -g 60 -c:a aac -b:a 256k -ar 48000 -t 15 -metadata title="ただいま" -movflags +faststart -y cinema.mp4
