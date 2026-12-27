require 'json'
require 'socket'
$monitor = UNIXSocket.new('qmp')
$monitor.gets
def qmp(name, args={})
  $monitor.puts JSON.generate(execute: name, arguments: args)
  loop do
    response = JSON.parse($monitor.gets)
    raise response.inspect if response['error']
    return response['return'] if response.key?('return')
  end
end
qmp('qmp_capabilities')
def keys(*seq)
  seq.each do |key|
    qmp('human-monitor-command',{'command-line'=>"sendkey #{key} 45"})
    sleep 0.13
  end
end
def type(text)
  keys(*text.chars.map{|c| {' '=>'spc','-'=>'minus','/'=>'slash','.'=>'dot'}[c] || c})
end
def capture(name)
  path="evidence/#{name}.png"
  qmp('screendump',{'filename'=>File.expand_path(path),'format'=>'png'})
  @w,@h=`identify -format '%w %h' #{path}`.split.map(&:to_i)
  @words=`tesseract #{path} stdout --psm 11 tsv 2>/dev/null`.lines.map{|line| line.strip.split("\t")}.select{|a| a.size==12 && a[0]=='5'}
  puts "#{name}: "+@words.map(&:last).join(' ')[0,600]
  @words.map(&:last).join(' ')
end
def click(pattern)
  hit=@words.find{|a| a.last.match?(pattern)}
  abort "Missing #{pattern}" unless hit
  x,y,w,h=hit[6,4].map(&:to_i)
  point(x+w/2,y+h/2)
end
def point(x,y)
  w=h=0
  events=[['x',x+w/2,@w],['y',y+h/2,@h]].map{|axis,p,size| {type:'abs',data:{axis:axis,value:p*32767/size}}}
  qmp('input-send-event',{events:events})
  sleep 0.4
  [true,false].each do |down|
    qmp('input-send-event',{events:[{type:'btn',data:{button:'left',down:down}}]})
    sleep 0.15
  end
end
$stdout.sync=true
if ARGV[0]=='live'
  sleep 65
  capture('live')
  exit
end
sleep 40
capture('settings')
keys('esc')
sleep 2
capture('system')
unless @words.any?{|a| a.last =~ /update/i}
  keys('alt-f2')
  sleep 1
  type('gnome-control-center system')
  keys('ret')
  sleep 6
  capture('panel')
end
click(/update/i)
sleep 2
capture('dialog')
point(@w/2,@h*555/1000)
sleep 8
def dialog(name,pattern)
  6.times do
    capture(name)
    text=`convert evidence/#{name}.png -gravity center -crop 36%x34%+0+0 +repage -resize 200% -colorspace Gray -threshold 52% -negate png:- | tesseract stdin stdout --psm 6 2>/dev/null`.split.join(' ')
    puts text
    return if text =~ pattern
    sleep 3
  end
  abort "Missing #{pattern}"
end
dialog('prompt',/available|update now/i)
keys('ret')
sleep 5
dialog('result',/installed|sign out/i)
keys('ret')
sleep 2
capture('again')
point(@w/2,@h*555/1000)
sleep 6
dialog('current',/up to date|Update Void packages/i)
