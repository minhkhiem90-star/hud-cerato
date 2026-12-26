"""Tao so do lap dat wiring.html; mo bang trinh duyet roi chup thanh images/lap-tren-xe.png."""
import base64, os
P=os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","")
f=base64.b64encode(open(P+"tools/BarlowCondensed-SemiBold.ttf","rb").read()).decode()
def badge(x,y,n,c): return f'<circle cx="{x}" cy="{y}" r="26" fill="{c}" stroke="#fff" stroke-width="3"/><text x="{x}" y="{y+11}" font-size="34" fill="#111" text-anchor="middle">{n}</text>'
B,G,A,W="#4DB8FF","#3DF08A","#FFB62E","#FFFFFF"
def t(x,y,s,z=30,c="#fff",a="start"): return f'<text x="{x}" y="{y}" font-size="{z}" fill="{c}" text-anchor="{a}">{s}</text>'
def box(x,y,w,h,c,a,b): return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="14" fill="#262B33" stroke="{c}" stroke-width="3"/>'+t(x+w/2,y+52,a,36,"#fff","middle")+t(x+w/2,y+92,b,28,"#B9C2CC","middle")
s=f'''<svg xmlns="http://www.w3.org/2000/svg" width="1600" height="2270" style="display:block"><style>@font-face{{font-family:B;src:url(data:font/ttf;base64,{f})}}text{{font-family:B}}</style>
<defs><linearGradient id="n" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#0A1330"/><stop offset="1" stop-color="#2A3353"/></linearGradient>
<marker id="m" markerWidth="8" markerHeight="8" refX="6" refY="4" orient="auto"><path d="M0,0L8,4L0,8z" fill="{G}"/></marker>
<marker id="mb" markerWidth="8" markerHeight="8" refX="6" refY="4" orient="auto"><path d="M0,0L8,4L0,8z" fill="{B}"/></marker>
<marker id="ma" markerWidth="8" markerHeight="8" refX="6" refY="4" orient="auto"><path d="M0,0L8,4L0,8z" fill="{A}"/></marker>
<clipPath id="c"><path d="M190,110H1410L1560,440H40Z"/></clipPath></defs>
<rect width="1600" height="2270" fill="#16191E"/>
{t(40,68,"A. Vị trí lắp, nhìn từ ghế lái",48)}
<g clip-path="url(#c)"><rect y="100" width="1600" height="180" fill="url(#n)"/><rect y="270" width="1600" height="180" fill="#15201B"/><path d="M640,270H700L1150,450H-100Z" fill="#2B2F37"/><path d="M640,270L-100,450M700,270L1150,450" stroke="#D8D8C8" stroke-width="5"/></g>
<path d="M190,110H1410L1560,440H40Z" fill="none" stroke="#3C434D" stroke-width="14"/>
<rect x="350" y="265" width="200" height="130" rx="8" fill="#fff" fill-opacity=".07" stroke="#B9C2CC" stroke-width="2" stroke-dasharray="8 7"/>{t(450,370,"68",110,W,"middle")}
<path d="M0,440Q800,405 1600,440V960H0Z" fill="#2B3038"/><path d="M0,520Q800,490 1600,520V545Q800,515 0,545Z" fill="#3A414B"/>
<path d="M290,560Q300,496 450,496T610,560V640H290Z" fill="#1B1F25"/><circle cx="375" cy="580" r="46" fill="#0D0F12" stroke="#59626E" stroke-width="3"/><circle cx="525" cy="580" r="46" fill="#0D0F12" stroke="#59626E" stroke-width="3"/>
<rect x="690" y="485" width="270" height="150" rx="10" fill="#0D0F12" stroke="#59626E" stroke-width="3"/>{t(825,570,"Màn hình xe",28,"#7E8995","middle")}
<rect x="1080" y="600" width="400" height="120" rx="16" fill="#242930" stroke="#3A414B" stroke-width="3"/>
<path d="M690,660H960V960H690Z" fill="#20242A"/>
<circle cx="450" cy="700" r="160" fill="none" stroke="#0B0C0E" stroke-width="34"/><circle cx="450" cy="700" r="160" fill="none" stroke="#454D58" stroke-width="3"/><path d="M300,700H600M450,720V850" stroke="#0B0C0E" stroke-width="40"/><circle cx="450" cy="705" r="56" fill="#15181C"/>
<path d="M372,437H528L552,480H348Z" fill="#050607" stroke="{G}" stroke-width="5"/><g transform="translate(450,473) scale(1,-.5)">{t(0,55,"68",68,W,"middle")}</g>
<path d="M552,466Q640,476 655,520V780Q655,815 700,815H775" fill="none" stroke="{A}" stroke-width="8"/>
<rect x="775" y="796" width="52" height="38" rx="5" fill="#0D0F12" stroke="{A}" stroke-width="4"/>{t(840,826,"USB",32,A)}
<rect x="1000" y="478" width="84" height="150" rx="12" fill="#0D0F12" stroke="{B}" stroke-width="4"/>{t(1042,562,"iPhone",24,W,"middle")}
<path d="M1042,466Q1000,412 800,420T574,450" fill="none" stroke="{B}" stroke-width="6" stroke-dasharray="4 14" stroke-linecap="round" marker-end="url(#mb)"/>{t(800,404,"Bluetooth",32,B,"middle")}
{badge(1115,480,1,B)}{badge(312,462,2,G)}{badge(620,800,3,A)}{badge(585,300,4,W)}
{t(40,1015,"1  iPhone chạy VietMap Live",34,B)}{t(40,1052,"Nối với mạch qua Bluetooth, để đâu trong xe cũng được",28,"#B9C2CC")}
{t(830,1015,"2  Mạch HUD đặt ngửa trên taplo",34,G)}{t(830,1052,"Phía trước cụm đồng hồ, dán đế chống trượt",28,"#B9C2CC")}
{t(40,1110,"3  Cáp USB-C sang cổng USB của xe",34,A)}{t(40,1147,"Đi dây theo khe taplo, tránh vô lăng và túi khí",28,"#B9C2CC")}
{t(830,1110,"4  Phim HUD dán ở mặt trong kính lái",34,W)}{t(830,1147,"Ngay chỗ số hiện lên, thấp dưới tầm nhìn đường",28,"#B9C2CC")}

<g transform="translate(0,1200)"><path d="M40,0H1560" stroke="#3A414B" stroke-width="2"/>{t(40,62,"B. Ánh sáng hắt lên kính, nhìn ngang",48)}
<path d="M0,650H240L300,620H640Q690,625 690,680V740H0Z" fill="#2B3038"/>
<path d="M300,620L800,200" stroke="#8FC7E8" stroke-width="12"/><path d="M800,200Q1050,160 1420,175" stroke="#59626E" stroke-width="14" fill="none"/>
<path d="M440,502L548,411" stroke="#fff" stroke-width="7" transform="translate(6,7)"/>
<g transform="rotate(15 456 601)"><rect x="396" y="592" width="120" height="17" rx="4" fill="#050607" stroke="{G}" stroke-width="4"/></g>
<path d="M430,612H508V632H425Z" fill="#0D0F12"/>
<path d="M458,588L492,464" stroke="{G}" stroke-width="6" marker-end="url(#m)"/><path d="M497,456L1112,403" stroke="{G}" stroke-width="6" marker-end="url(#m)"/>
<path d="M490,456L285,474" stroke="{G}" stroke-width="4" stroke-dasharray="10 9"/>
<g opacity=".8">{t(225,498,"68",72,G,"middle")}</g>
<circle cx="1185" cy="395" r="62" fill="#C9A184"/><path d="M1122,385Q1125,322 1190,322T1250,410Q1225,350 1122,385Z" fill="#2A2320"/><circle cx="1140" cy="400" r="8" fill="#111"/><path d="M1130,740Q1110,480 1190,462T1290,740Z" fill="#3E5570"/>
<path d="M1300,740L1350,420" stroke="#454D58" stroke-width="50" stroke-linecap="round"/><path d="M745,540L805,690" stroke="#0B0C0E" stroke-width="22" stroke-linecap="round"/><path d="M690,650L775,615" stroke="#454D58" stroke-width="12"/><path d="M1165,520Q1050,680 800,625" stroke="#3E5570" stroke-width="34" fill="none" stroke-linecap="round"/>
{t(830,255,"Kính lái",32,"#8FC7E8")}{t(560,505,"Phim HUD",30)}{t(545,575,"Mạch HUD",30,G)}{t(545,606,"kê nghiêng nhẹ",26,G)}{t(225,392,"Mắt thấy số nổi",30,G,"middle")}{t(225,424,"ngoài kính",30,G,"middle")}{t(1185,300,"Mắt người lái",30,W,"middle")}</g>

<g transform="translate(0,1975)"><path d="M40,-10H1560" stroke="#3A414B" stroke-width="2"/>{t(40,52,"C. Sơ đồ nối",48)}
{box(40,85,330,115,B,"iPhone","VietMap Live")}{box(635,85,330,115,G,"Mạch HUD","ESP32-S3 2.8 inch")}{box(1230,85,330,115,A,"Cổng USB của xe","hoặc tẩu sạc 5V")}
<path d="M378,142H622" stroke="{B}" stroke-width="6" stroke-dasharray="4 14" stroke-linecap="round" marker-end="url(#mb)"/><path d="M1222,142H980" stroke="{A}" stroke-width="7" marker-end="url(#ma)"/>
{t(500,120,"Bluetooth",30,B,"middle")}{t(500,185,"chỉ đường, tốc độ",26,"#B9C2CC","middle")}{t(1100,120,"Cáp USB-C",30,A,"middle")}{t(1100,185,"chỉ cấp điện",26,"#B9C2CC","middle")}
{t(40,262,"Hình minh họa, không đúng tỉ lệ. Vị trí cổng USB tùy từng xe.",28,"#B9C2CC")}</g></svg>'''
open("wiring.html","w").write('<meta charset="utf-8"><body style="margin:0">'+s)
