// Run from the package root with Node, @napi-rs/canvas and Inter installed.
const {createCanvas}=require("@napi-rs/canvas");
const canvas=createCanvas(2048,2048);
 const c=canvas.getContext('2d'), ink='#191b22',dim='#686c76',yellow='#ffda21',gray='#f1f2f5',white='#ffffff',lime='#146f49';
 function box(x,y,w,h,r,col){c.fillStyle=col;c.beginPath();c.roundRect(x,y,w,h,r);c.fill()}
 function text(s,x,y,size,weight=550,col=ink,align='left',max=360){
  c.font=(weight>=600?'bold':'normal')+' '+size+'px Inter, Arial, sans-serif';c.textAlign=align;c.fillStyle=col;c.fillText(s,x,y,max);
 }
 function line(x,y,X,Y,w,color){c.beginPath();c.moveTo(x,y);c.lineTo(X,Y);c.strokeStyle=color;c.lineWidth=w;c.lineCap='round';c.stroke()}
 function dot(x,y,r,color){c.fillStyle=color;c.beginPath();c.arc(x,y,r,0,Math.PI*2);c.fill()}
 function pin(x,y,letter,col){dot(x,y,10,col);text(letter,x,y+4,12,750,col===ink?white:ink,'center')}
 function at(x,y,f){c.save();c.translate(x,y);f();c.restore()}
 function phone(){
  box(0,0,360,640,34,'#0e0f13');box(5,5,350,630,30,gray);
  box(21,22,32,32,11,yellow); for(let j=0;j<2;j++)for(let i=0;i<3;i++)if((i+j)%2==0)box(25+i*8,30+j*8,8,8,1,ink);
  text('Яндекс Такси',63,44,21,750);box(262,26,75,24,12,'#e1e4eb');text('CCD  /  01',299,42,12,710,'#4e5565','center');
  box(21,67,318,60,17,ink);text('За смену',36,89,13,550,'#bfc4d0');text('Поездки',194,89,13,550,'#bfc4d0');text('Рейтинг',265,89,13,550,'#bfc4d0');
  box(120,624,120,4,2,ink);
 }
 function action(label,alt){
  box(21,541,318,50,16,yellow);text(label,39,573,18,700,ink,'left',225);box(286,552,39,28,8,'#ffe979');text('F8',305,571,14,750,ink,'center');
  text(alt,180,612,13,560,dim,'center',320);
 }
 function hero(big,small){
  text(big,180,252,31,760,ink,'center',303);text(small,180,283,15,500,dim,'center',299)
 }
 function detail(arr){
  box(21,319,318,194,20,white);
  arr.forEach(([a,b],i)=>{let y=346+61*i;dot(42,y+4,10,i?gray:yellow);text(''+(i+1),42,y+8,12,750,ink,'center');text(a,62,y,16,675);text(b,62,y+21,13,500,dim,'left',260);if(i<2)line(62,y+36,321,y+36,1,gray)})
 }
 const jobs=[
 ['Ruber','По навигатору CCD','Маршрут пассажира','Откройте Ruber в телефоне игры',190,'+ 24 ₽/мин'],
 ['Эконом','Старый район','Современный район','У остановки • один пассажир',340,'Карта'],
 ['Комфорт','Современный район','Старый район','У парковки • без музыки',485,'Наличные'],
 ['Эконом','Старый район','Автодром','У светофора • с рюкзаком',390,'Карта'],
 ['Комфорт+','Автодром','Современный район','У въезда • два пассажира',620,'Карта'],
 ['Комфорт','Современный район','Автодром','У перехода • с багажом',530,'Наличные'],
 ['Эконом','Автодром','Старый район','У парковки • один пассажир',370,'Карта']
 ];
 for(let i=0;i<5;i++)at(i*372,0,()=>{
  phone();
  if(i==0){dot(180,186,32,yellow);for(let n=0;n<3;n++)line(168,173+n*12,192-(n%2)*7,173+n*12,4,ink);
   hero('Начать смену','Свободное вождение  •  CCD 1');
   detail([['Выберите заказ','F7 переключает предложения'],['Подтверждайте остановки','Нажимайте F8 на каждом этапе'],['Сверните телефон','F6 скрывает панель на ходу']]);action('Выйти на линию','F6   Скрыть телефон')}
  if(i==1){dot(27,156,5,'#20a967');text('На линии',41,162,20,720);text('ещё',153,160,12,490,dim);text('с',210,160,12,490,dim);text('F7   Выбрать',336,161,14,600,dim,'right');action('Принять заказ','F9   Итоги смены      •      F6   Скрыть')}
  if(i==2){box(21,442,318,82,19,white);text('Время этапа',38,468,14,530,dim);text('Стоимость',319,468,14,530,dim,'right')}
  if(i==3){dot(180,190,33,'#c7f5d9');line(166,190,176,200,5,lime);line(176,200,195,180,5,lime);
   hero('Поездка завершена','Оплата зачислена в доход смены');
   box(21,310,318,190,21,white);text('Сумма поездки, ₽',180,349,17,520,dim,'center');
   line(39,426,321,426,1,gray);text('В пути',39,465,16,540,dim);action('К заказам','F9   Итоги смены      •      F6   Скрыть')}
  if(i==4){dot(180,190,33,yellow);text('?',180,202,33,750,ink,'center');
   hero('Отменить заказ?','Поездка останется без оплаты');
   detail([['Рейтинг снизится','Минус 0,1 балла за отмену'],['Если едете по Ruber','Отмените поездку и в самой игре'],['Можно продолжить','F9 вернёт к текущей поездке']]);action('Да, отменить','F9   Назад      •      F6   Скрыть')}
 });
 jobs.forEach(([type,a,b,msg,cost,pay],i)=>{
  for(let sel=0;sel<2;sel++)at(sel*328,650+i*120,()=>{
   box(0,0,318,112,17,sel?yellow:white);box(2,2,314,108,15,sel?'#fff9de':white);
   text(type,16,26,15,700,i?dim:lime);text(pay,120,26,13,530,dim);text(cost+' ₽',300,27,19,750,ink,'right');
   line(25,55,25,83,2,'#d3d5db');pin(25,53,'А',yellow);pin(25,84,'Б',ink);
   text(a,45,59,16,630);text(b,45,90,16,540);
   if(sel)dot(294,72,6,'#efb300')
  });
  at(670,650+i*120,()=>{
   box(0,0,318,114,18,white);line(25,27,25,60,2,'#d3d5db');pin(25,25,'А',yellow);pin(25,57,'Б',ink);
   text(a,45,31,17,650);text(b,45,63,17,540);text(msg,15,96,14,510,dim);
  })
 });
 ['Подача','Ожидание','В пути'].forEach((s,i)=>at(1000+i*332,650,()=>{
   box(0,0,318,43,0,gray);dot(6,22,5,'#20a967');text(s,19,30,22,730);text('F7   Карта',316,29,14,560,dim,'right');
   at(-21,48-541,()=>action(['На месте','Пассажир в машине','Завершить поездку'][i],'F9   Отменить      •      F6   Скрыть'));
 }));
 at(1000,790,()=>{
  box(0,0,318,115,17,ink);
  for(let i=0;i<4;i++){let x=22+92*i;line(x,20,x,96,1,'#343842')}
  line(30,40,83,40,5,yellow);line(83,40,110,68,5,yellow);line(110,68,190,68,5,yellow);line(190,68,217,40,5,yellow);line(217,40,286,40,5,yellow);
  pin(30,40,'А',yellow);pin(286,40,'Б',white);text('Схема  •  F7 открыть навигатор',159,99,13,550,white,'center')
 });
 at(1000,920,()=>{box(0,0,318,115,17,ink);text('Навигатор CCD',159,48,20,670,white,'center');text('Настройте область GPS в ReShade',159,78,14,520,'#dfe1ea','center')});
 at(1332,790,()=>{
  box(0,0,318,375,18,white);dot(159,78,34,yellow);
  for(let i=0;i<3;i++)box(141+i*14,81-10*i,8,15+10*i,2,ink);
  text('Итоги смены',159,157,27,770,ink,'center');text('Доход и рейтинг указаны сверху',159,191,15,480,dim,'center');
  text('Отменено заказов',21,258,16,570);text('F9   Вернуться на линию',159,335,15,570,dim,'center');
  at(-21,395-541,()=>action('Новая смена','Доход и счётчики обнулятся'))
 });
 // Schematic district network, no geographic scale or turn-by-turn claims.
 const groups=[[0,1],[1,0],[0,2],[2,1],[1,2],[2,0]];
 groups.forEach(([a,b],n)=>at(1670,800+n*125,()=>{
  box(0,0,318,115,17,ink);
  const pts=[[49,38],[254,38],[147,79]];
  for(let i=0;i<3;i++)line(...pts[i],...pts[(i+1)%3],3,'#454857');
  line(...pts[a],...pts[b],4,yellow);
  const x=(pts[a][0]+pts[b][0])/2,y=(pts[a][1]+pts[b][1])/2;
  const angle=Math.atan2(pts[b][1]-pts[a][1],pts[b][0]-pts[a][0]);
  for(let k of [-1,1])line(x,y,x-9*Math.cos(angle+k*.67),y-9*Math.sin(angle+k*.67),3,yellow);
  for(let i=0;i<3;i++){
   const [u,v]=pts[i];
   dot(u,v,4,'#626875');
   if(i===a||i===b)pin(u,v,i===a?'А':'Б',i===a?yellow:white);
   text(['Старый','Современный','Автодром'][i],u,v+(i===2?23:-17),12,580,i===a||i===b?white:'#9da2ae','center')
  }
  text('СХЕМА',16,100,10,650,'#979da8')
 }));
 const chars='0123456789:₽.,';
 for(let i=0;i<chars.length;i++)for(let j=0;j<2;j++)text(chars[i],17+i*36,1532+j*52,32,700,j?ink:white,'center',31);
require("fs").writeFileSync("reshade-shaders/Textures/CCD_Shift.png",canvas.toBuffer("image/png"));
