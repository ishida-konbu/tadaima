#!/bin/bash
set -e
ffprobe -v error -show_entries format=duration,size,format_name:format_tags=title:stream=codec_name,duration,width,height,pix_fmt,avg_frame_rate,sample_rate,channels,nb_frames,start_time,color_space -of json cinema.mp4 
ffmpeg -hide_banner -nostdin -i cinema.mp4 -af "ebur128=peak=true" -vn -f null - 2>&1 | tail -12
ffmpeg -hide_banner -v error -xerror -i cinema.mp4 -vf 'fps=2,scale=352:-2,tile=5x6' -frames:v 1 -y sequence.png
ffmpeg -hide_banner -v error -xerror -i cinema.mp4 -vf "select='between(n,372,391)',scale=400:-2,tile=4x5" -frames:v 1 -y landing.png
ffmpeg -hide_banner -v error -i cinema.mp4 -vn -ac 1 -ar 24000 -y listen.wav
python3 inspect_motion.py cinema.mp4 
