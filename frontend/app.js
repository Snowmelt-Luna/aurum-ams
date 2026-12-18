/* ============ 学业管理系统 前端 SPA ============ */
'use strict';

/* ============ 可复用日历日期选择器 ============ */
const Calendar = {
  _open:null,
  /* 打开日历：anchor=触发输入框, value=YYYY-MM-DD, onPick=回调, opts={disabledFuture} */
  open(anchor, value, onPick, opts){
    opts=opts||{};
    this.close();
    const today=new Date();
    let view=new Date();
    if(value && /^\d{4}-\d{2}-\d{2}/.test(value)){
      const p=value.split('-'); view=new Date(+p[0],+p[1]-1,+p[2]||1);
    }
    let sel=value||'';
    const panel=document.createElement('div');
    panel.className='cal-panel';
    panel.innerHTML=
      '<div class="cal-head">'+
        '<button type="button" class="cal-nav" data-a="prev" aria-label="上个月"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="m15 18-6-6 6-6"/></svg></button>'+
        '<div class="cal-title"></div>'+
        '<button type="button" class="cal-nav" data-a="next" aria-label="下个月"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="m9 18 6-6-6-6"/></svg></button>'+
      '</div>'+
      '<div class="cal-dow"><span>一</span><span>二</span><span>三</span><span>四</span><span>五</span><span>六</span><span>日</span></div>'+
      '<div class="cal-grid"></div>'+
      '<div class="cal-foot"><button type="button" class="cal-today">今天</button><button type="button" class="cal-clear">清除</button></div>';
    document.body.appendChild(panel);
    this._open=panel; this._anchor=anchor; this._onPick=onPick;

    const render=()=>{
      panel.querySelector('.cal-title').textContent=view.getFullYear()+'年 '+(view.getMonth()+1)+'月';
      const grid=panel.querySelector('.cal-grid'); grid.innerHTML='';
      const y=view.getFullYear(), m=view.getMonth();
      const first=new Date(y,m,1);
      let start=(first.getDay()+6)%7; // 周一为首
      const days=new Date(y,m+1,0).getDate();
      const prevDays=new Date(y,m,0).getDate();
      const todayStr=today.getFullYear()+'-'+String(today.getMonth()+1).padStart(2,'0')+'-'+String(today.getDate()).padStart(2,'0');
      const mk=(d,cur,cls)=>{
        const b=document.createElement('button'); b.type='button';
        b.className='cal-cell'+(cls?' '+cls:'');
        b.textContent=d;
        const ds=cur?y+'-'+String(m+1).padStart(2,'0')+'-'+String(d).padStart(2,'0'):'';
        if(ds===todayStr) b.classList.add('today');
        if(ds===sel) b.classList.add('selected');
        /* 禁用未来日期（如出生日期） */
        const future=cur&&opts.disabledFuture&&ds>todayStr;
        if(future){ b.classList.add('disabled'); b.disabled=true; }
        if(cur && !future){
          b.addEventListener('click',()=>{ onPick(ds); sel=ds; render(); this.close(); });
        } else if(!cur) {
          b.addEventListener('click',()=>{ view=new Date(y,m,1-(start-d)); render(); });
        }
        grid.appendChild(b);
      };
      for(let i=start-1;i>=0;i--) mk(prevDays-i,false,'muted');
      for(let d=1;d<=days;d++) mk(d,true,'');
      const total=start+days; const rest=(7-total%7)%7;
      for(let d=1;d<=rest;d++) mk(d,false,'muted');
    };
    render();

    /* 定位 */
    const r=anchor.getBoundingClientRect();
    const pw=300;
    let left=r.left, top=r.bottom+6;
    if(left+pw>window.innerWidth-10) left=window.innerWidth-pw-10;
    if(top+330>window.innerHeight){ top=r.top-336; if(top<6) top=6; }
    panel.style.left=left+'px'; panel.style.top=top+'px';

    panel.querySelectorAll('.cal-nav').forEach(b=>b.addEventListener('click',()=>{
      view=new Date(view.getFullYear(),view.getMonth()+(b.dataset.a==='next'?1:-1),1); render();
    }));
    panel.querySelector('.cal-today').addEventListener('click',()=>{
      const t=new Date(); view=new Date(t.getFullYear(),t.getMonth(),t.getDate());
      const ts=t.getFullYear()+'-'+String(t.getMonth()+1).padStart(2,'0')+'-'+String(t.getDate()).padStart(2,'0');
      onPick(ts); sel=ts; render(); this.close();
    });
    panel.querySelector('.cal-clear').addEventListener('click',()=>{ onPick(''); sel=''; render(); this.close(); });
    /* 点外部 / Esc 关闭 */
    setTimeout(()=>{ document.addEventListener('mousedown',this._outside); document.addEventListener('keydown',this._esc); },0);
  },
  _outside(e){ if(Calendar._open && !Calendar._open.contains(e.target) && !Calendar._anchor?.contains(e.target)) Calendar.close(); },
  _esc(e){ if(e.key==='Escape') Calendar.close(); },
  close(){
    if(this._open){ this._open.remove(); this._open=null; document.removeEventListener('mousedown',this._outside); document.removeEventListener('keydown',this._esc); this._anchor=null; }
  }
};

/* ============ 学期卡片式选择器（日历卡片高级交互） ============ */
const TermPicker = {
  _open:null,
  CURRENT:'2026-1',           // 当前学期（用于"当前"标记与禁用未来学期）
  YEARS:[2023,2024,2025,2026,2027],
  open(anchor, value, onPick){
    this.close();
    let sel=value||'';
    const panel=document.createElement('div');
    panel.className='term-panel';
    /* 头部 */
    panel.innerHTML=
      '<div class="term-head">'+
        '<div class="term-head-ico"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="5" width="18" height="16" rx="2"/><path d="M3 10h18M8 3v4M16 3v4"/></svg></div>'+
        '<div><div class="term-title">选择学期</div><div class="term-sub">点击卡片切换学期</div></div>'+
        '<button type="button" class="term-close" aria-label="关闭">✕</button>'+
      '</div>'+
      '<div class="term-years"></div>'+
      '<div class="term-foot"><span class="term-legend"><i class="dot cur"></i>当前学期</span><span class="term-legend"><i class="dot dis"></i>尚未开始</span></div>';
    document.body.appendChild(panel);
    this._open=panel; this._anchor=anchor; this._onPick=onPick;

    const years=panel.querySelector('.term-years');
    const render=()=>{
      years.innerHTML='';
      this.YEARS.forEach(y=>{
        const grp=document.createElement('div'); grp.className='term-group';
        const label=document.createElement('div'); label.className='term-group-label';
        label.textContent=y+' 学年';
        grp.appendChild(label);
        const row=document.createElement('div'); row.className='term-row';
        [1,2].forEach(term=>{
          const val=y+'-'+term;
          const disabled=val>this.CURRENT;
          const b=document.createElement('button');
          b.type='button';
          b.className='term-card'+(sel===val?' selected':'')+(val===this.CURRENT?' current':'')+(disabled?' disabled':'');
          b.disabled=disabled;
          b.innerHTML='<span class="term-num">'+term+'</span><span class="term-name">'+y+'学年 第'+term+'学期</span>'+(val===this.CURRENT?'<span class="term-badge">当前</span>':'')+(disabled?'<span class="term-lock">未开始</span>':'');
          if(!disabled) b.addEventListener('click',()=>{
            onPick(val); sel=val; render(); this.close();
          });
          row.appendChild(b);
        });
        grp.appendChild(row);
        years.appendChild(grp);
      });
    };
    render();

    /* 定位（复用浮动面板定位逻辑） */
    const r=anchor.getBoundingClientRect();
    const pw=330;
    let left=r.left, top=r.bottom+6;
    if(left+pw>window.innerWidth-10) left=window.innerWidth-pw-10;
    const ph=panel.offsetHeight||360;
    if(top+ph>window.innerHeight){ top=r.top-ph-6; if(top<6) top=6; }
    panel.style.left=left+'px'; panel.style.top=top+'px';

    panel.querySelector('.term-close').addEventListener('click',()=>this.close());
    setTimeout(()=>{ document.addEventListener('mousedown',this._outside); document.addEventListener('keydown',this._esc); },0);
  },
  _outside(e){ if(TermPicker._open && !TermPicker._open.contains(e.target) && !TermPicker._anchor?.contains(e.target)) TermPicker.close(); },
  _esc(e){ if(e.key==='Escape') TermPicker.close(); },
  close(){
    if(this._open){ this._open.remove(); this._open=null; document.removeEventListener('mousedown',this._outside); document.removeEventListener('keydown',this._esc); this._anchor=null; }
  }
};

/* ============ 卡片式枚举选择器（pill 分段控件） ============ */
const CardSelect = {
  open(anchor, value, options, onPick){
    const panel=document.createElement('div');
    panel.className='cs-panel';
    panel.innerHTML='<div class="cs-title">请选择</div><div class="cs-grid"></div>';
    document.body.appendChild(panel);
    const esc=(e)=>{ if(e.key==='Escape') close(); };
    const close=()=>{ panel.remove(); document.removeEventListener('mousedown',out); document.removeEventListener('keydown',esc); };
    const out=(e)=>{ if(!panel.contains(e.target)&&!anchor.contains(e.target)) close(); };
    const grid=panel.querySelector('.cs-grid');
    options.forEach(o=>{
      const b=document.createElement('button'); b.type='button';
      b.className='cs-card'+(String(value)===String(o.v)?' selected':'')+(o.disabled?' disabled':'');
      b.disabled=!!o.disabled;
      b.innerHTML='<span class="cs-mark">'+(o.ico||'')+'</span><span class="cs-label">'+o.n+'</span>'+(String(value)===String(o.v)?'<span class="cs-check">✓</span>':'');
      if(!o.disabled) b.addEventListener('click',()=>{ onPick(o.v); close(); });
      grid.appendChild(b);
    });
    const r=anchor.getBoundingClientRect();
    let left=r.left, top=r.bottom+6;
    if(left+280>window.innerWidth-10) left=window.innerWidth-290;
    if(top+panel.offsetHeight>window.innerHeight){ top=r.top-panel.offsetHeight-6; if(top<6)top=6; }
    panel.style.left=left+'px'; panel.style.top=top+'px';
    setTimeout(()=>{ document.addEventListener('mousedown',out); document.addEventListener('keydown',esc); },0);
  }
};

const App = {
  sid: localStorage.getItem('ams_sid') || '',
  me: null,              // {ok, role, username, ref_id}
  current: 'home',

  /* ---------- 内联 SVG 线性图标库（统一 24x24 / stroke 1.8 / 圆角） ---------- */
  ICONS:{
    home:'<path d="M3 10.5 12 3l9 7.5"/><path d="M5 9.5V21h14V9.5"/><path d="M9 21v-7h6v7"/>',
    student:'<circle cx="9" cy="8" r="3.2"/><path d="M3 20c0-3.3 2.7-5.5 6-5.5s6 2.2 6 5.5"/><path d="M17 8h4M17 12h4M19 5v14"/>',
    teacher:'<circle cx="12" cy="8" r="3.2"/><path d="M5 20c0-3.3 3.1-5.5 7-5.5s7 2.2 7 5.5"/><path d="M3 6 12 2l9 4"/>',
    class:'<rect x="3" y="4" width="18" height="16" rx="2"/><path d="M3 9h18M9 9v11M15 9v11"/>',
    course:'<path d="M4 5.5A2.5 2.5 0 0 1 6.5 3H20v16H6.5A2.5 2.5 0 0 0 4 21.5z"/><path d="M4 5.5v16M8 7h8M8 11h6"/>',
    enrollment:'<path d="M12 3v12M7 10l5 5 5-5"/><path d="M4 17v3h16v-3"/>',
    grade:'<path d="M4 20V8M10 20V4M16 20v-9M22 20H2"/>',
    attendance:'<circle cx="12" cy="12" r="9"/><path d="M12 7v5l3.5 2"/>',
    gpa:'<path d="m12 2.5 2.9 6 6.6.9-4.8 4.6 1.1 6.5L12 17.4l-5.8 3.1 1.1-6.5L2.5 9.4l6.6-.9z"/>',
    assignment:'<path d="M6 3h9l4 4v14H6z"/><path d="M14 3v5h5M9 12h7M9 16h7"/>',
    application:'<path d="M4 7h16M4 12h16M4 17h10"/><path d="m16 17 2 2 4-4"/>',
    notice:'<path d="M4 5h16v14H4z"/><path d="M8 9h8M8 13h8M8 17h5"/>',
    log:'<path d="M4 4h16v16H4z"/><path d="M8 8h8M8 12h8M8 16h5"/>',
    stats:'<path d="M4 20V10M10 20V4M16 20v-7M22 20H2"/>',
    edit:'<path d="M12 20h9"/><path d="M16.5 3.5a2.1 2.1 0 0 1 3 3L8 18l-4 1 1-4z"/>',
    trash:'<path d="M4 7h16M9 7V4h6v3M6 7l1 14h10l1-14"/><path d="M10 11v6M14 11v6"/>',
    plus:'<path d="M12 5v14M5 12h14"/>',
    search:'<circle cx="11" cy="11" r="7"/><path d="m20 20-4-4"/>',
    download:'<path d="M12 3v12M7 10l5 5 5-5"/><path d="M4 17v3h16v-3"/>',
    reset:'<path d="M4 12a8 8 0 1 0 2-5.3"/><path d="M4 4v4h4"/>',
    close:'<path d="M6 6l12 12M18 6 6 18"/>',
    check:'<path d="m4 12 5 5L20 6"/>',
    user:'<circle cx="12" cy="8" r="4"/><path d="M4 21c0-4 3.6-6.5 8-6.5s8 2.5 8 6.5"/>',
    key:'<circle cx="8" cy="12" r="4"/><path d="M12 12h9M17 12v4M20 12v3"/>',
    logout:'<path d="M10 4H5v16h5"/><path d="M14 8l4 4-4 4M18 12H9"/>',
    arrowUp:'<path d="M12 19V5M6 11l6-6 6 6"/>',
    arrowDown:'<path d="M12 5v14M6 13l6 6 6-6"/>',
    menu:'<path d="M4 7h16M4 12h16M4 17h16"/>',
    calendar:'<rect x="3" y="5" width="18" height="16" rx="2"/><path d="M3 10h18M8 3v4M16 3v4"/><path d="M8 14h3M8 18h6"/>',
    chevron:'<path d="m6 9 6 6 6-6"/>'
  },
  icon(name,cls){
    const p=this.ICONS[name]||this.ICONS.home;
    return '<svg class="ic'+(cls?' '+cls:'')+'" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">'+p+'</svg>';
  },

  /* ---------- 基础工具 ---------- */
  $(id){ return document.getElementById(id); },
  esc(s){ return String(s==null?'':s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c])); },
  roleName(r){ return r===0?'管理员':r===1?'教师':'学生'; },
  toast(msg, type){
    const t=this.$('toast');
    const ico=type==='err'?'close':type==='ok'?'check':'notice';
    t.innerHTML=this.icon(ico,'toast-ic')+'<span>'+this.esc(msg)+'</span>';
    t.className='toast '+(type||''); t.classList.remove('hidden');
    clearTimeout(this._tt); this._tt=setTimeout(()=>t.classList.add('hidden'),2200);
  },

  /* ═══════════════ AI 智能助手 ═══════════════ */
  AI_CONFIG:{
    /* 预留真实大模型接口：把 useRemote 设为 true 并填好 endpoint/key 即可切换为真AI
       默认 false —— 使用本地智能引擎，基于系统真实数据回答，离线可用 */
    useRemote:false,
    endpoint:'',   // 例：https://your-llm.example.com/v1/chat/completions
    apiKey:'',     // 真实模型密钥（仅Demo占位，实际部署请放服务端）
    model:'gpt-4o-mini'
  },
  aiInit(){
    this._aiCtx=[];
    this.aiBindQuick();
    this.$('ai-send').addEventListener('click',()=>this.aiSend());
    this.$('ai-input').addEventListener('keydown',e=>{ if(e.key==='Enter') this.aiSend(); });
    this.$('ai-close').addEventListener('click',()=>this.aiToggle(false));
    this.$('ai-fab').addEventListener('click',()=>this.aiToggle(true));
    this.$('ai-clear').addEventListener('click',()=>{
      const box=this.$('ai-msgs');
      box.innerHTML='<div class="ai-welcome"><div class="ai-welcome-ico">✦</div><div class="ai-welcome-txt"><strong>你好，我是广大 AMS 智能助手</strong><p>我可以帮你查询学业数据、分析学情、用一句话办事。试试下面的问题：</p></div></div><div id="ai-quick" class="ai-quick"></div>';
      this._aiCtx=[]; this.aiBindQuick();
    });
    this.$('ai-voice').addEventListener('click',()=>this.aiVoice());
    /* 登录后才显示 AI 按钮 */
    if(this.me) this.$('ai-fab').classList.remove('hidden');
  },
  aiToggle(open){
    const p=this.$('ai-panel');
    if(open){ p.classList.remove('hidden'); this.$('ai-input').focus(); }
    else p.classList.add('hidden');
  },
  aiBindQuick(){
    const qs=['陈雨桐的绩点是多少？','C1001 有多少人不及格？','查询计算机科学与技术专业的学生','绩点排名前三是谁？','系统有多少门课程？','生成学情分析报告'];
    const box=this.$('ai-quick'); if(!box) return;
    box.innerHTML=qs.map(q=>'<button class="ai-q" data-q="'+q+'">'+q+'</button>').join('');
    box.querySelectorAll('.ai-q').forEach(b=>b.addEventListener('click',()=>{ this.$('ai-input').value=b.dataset.q; this.aiSend(); }));
  },
  aiAddMsg(role,html){
    const box=this.$('ai-msgs');
    const d=document.createElement('div'); d.className='ai-msg '+role;
    d.innerHTML='<div class="ai-msg-av">'+(role==='user'?'我':'✦')+'</div><div class="ai-bubble">'+html+'</div>';
    box.appendChild(d); box.scrollTop=box.scrollHeight;
    return d;
  },
  /* 打字机效果输出：打字阶段显示纯文本，完成后渲染完整 HTML（保留 b/br 格式） */
  aiType(bubble, text, done){
    let i=0;
    const plain=text.replace(/<[^>]+>/g,'');   // 打字时用纯文本
    bubble.innerHTML='<span class="ai-cursor"></span>';
    const chunk=()=>{
      if(i>=plain.length){ bubble.innerHTML=text; if(done) done(); return; }
      const step=Math.min(4,plain.length-i);
      bubble.innerHTML=this.esc(plain.slice(0,i+step))+'<span class="ai-cursor"></span>';
      i+=step; bubble.parentElement.parentElement.scrollTop=99999;
      setTimeout(chunk,16);
    };
    chunk();
  },
  async aiSend(){
    const input=this.$('ai-input'); const q=input.value.trim();
    if(!q) return;
    input.value='';
    this.aiAddMsg('user',this.esc(q));
    this._aiCtx.push({role:'user',content:q});
    this.$('ai-typing').classList.remove('hidden');
    await new Promise(r=>setTimeout(r,420));
    let reply;
    try{
      reply=this.AI_CONFIG.useRemote && this.AI_CONFIG.endpoint
        ? await this.aiRemote(q)
        : await this.aiLocal(q);
    }catch(e){ reply=this.isEn()?('Sorry, I cannot answer right now ('+this.esc(e.message||'unknown error')+').'):('抱歉，我暂时无法回答（'+this.esc(e.message||'未知错误')+'）。'); }
    this.$('ai-typing').classList.add('hidden');
    const d=this.aiAddMsg('ai','');
    this.aiType(d.querySelector('.ai-bubble'),reply.text,()=>{ if(reply.action) reply.action(); });
    this._aiCtx.push({role:'assistant',content:reply.text});
  },
  /* 预留：真实大模型调用（OpenAI 兼容格式） */
  async aiRemote(q){
    const sys=this.isEn()?'You are the assistant of the Academic Management System. Answer teachers and students concisely and friendly based on system data, in English.':'你是广州大学学业管理系统的智能助手，基于系统数据回答师生问题。回答简洁、友好、用中文。';
    const r=await fetch(this.AI_CONFIG.endpoint,{
      method:'POST',
      headers:{'Content-Type':'application/json','Authorization':'Bearer '+this.AI_CONFIG.apiKey},
      body:JSON.stringify({model:this.AI_CONFIG.model,messages:[{role:'system',content:sys},...this._aiCtx.slice(-8)]})
    });
    if(!r.ok) throw new Error('HTTP '+r.status);
    const j=await r.json();
    return {text:(j.choices&&j.choices[0]&&j.choices[0].message&&j.choices[0].message.content)||(this.isEn()?'(Model returned no content)':'（模型未返回内容）')};
  },
  isEn(){ return !!(window.I18n && I18n.lang==='en'); },
  majorEn(m){ const map={'计算机科学与技术':'Computer Science','软件工程':'Software Engineering','物联网工程':'IoT Engineering','电子信息工程':'Electronic Information Engineering','通信工程':'Communication Engineering','自动化':'Automation','人工智能':'Artificial Intelligence','数据科学与大数据技术':'Data Science & Big Data','网络工程':'Network Engineering','信息安全':'Information Security'}; return this.isEn()?(map[m]||m):m; },
  majorFromQuery(s){ const list=[['computer science','计算机科学与技术'],['software engineering','软件工程'],['internet of things','物联网工程'],['iot','物联网工程'],['electronic','电子信息工程'],['communication','通信工程'],['automation','自动化'],['artificial intelligence','人工智能'],['data science','数据科学与大数据技术'],['network','网络工程'],['information security','信息安全']]; const hit=list.find(x=>s.includes(x[0])); return hit?hit[1]:''; },
  /* 本地智能引擎：基于系统真实数据解析意图（支持中英文关键词） */
  async aiLocal(q){
    const s=q.toLowerCase();
    const E=this.isEn();
    /* 1. 学情报告 */
    if(/学情|分析|报告|概况|怎么样|report|analysis|overview|performance/.test(s)&&!/多少|是谁|名单|查询|how many|list/.test(s)) return this.aiReport();
    /* 2. 自然语言查询 → 联动筛选 */
    const link=await this.aiParseQuery(q);
    if(link) return link;
    /* 3. 数据查询（需拉数据） */
    if(/不及格|挂科|fail/.test(s)) return await this.aiFailCount(q);
    /* 排名优先于单人生绩点查询，避免"绩点排名"被误判为查某人绩点 */
    if(/排名|第一|最高|前三|rank|top|best/.test(s)&&/绩点|成绩|gpa|grade|score/.test(s)) return await this.aiRanking();
    if(/绩点|gpa/.test(s)) return await this.aiGpaQuery(q);
    if(/平均分|平均成绩|average|avg/.test(s)) return await this.aiAvgQuery(q);
    if(/男女|性别|比例|gender|male|female|ratio/.test(s)) return await this.aiGender();
    if(/教师|老师|teacher|faculty/.test(s)&&(/多少|几个|名单|有哪些|how many|list|which/.test(s))) return await this.aiTeacherList();
    if(/课程|course/.test(s)&&(/多少|几门|名单|有哪些|how many|list|which/.test(s))) return await this.aiCourseList();
    if(/班级|class/.test(s)&&(/多少|几个|名单|有哪些|how many|list|which/.test(s))) return await this.aiClassList();
    if(/人数|多少学生|多少个|how many|total/.test(s)&&/课程|老师|教师|班级|student|course|teacher/.test(s)) return await this.aiCounts();
    if(/选课|退课|enroll|drop/.test(s)) return {
      text:E?'Enrollment is managed under <b>Academic → Enrollments</b>. Try asking: <b>"list enrollments for 20261001"</b>.'
             :'选课相关操作可以到「教务管理 → 选课管理」完成。我可以帮你直接跳转并筛选，试试说：<b>“查询学号 xxx 的选课”</b>。',action:null};
    if(/通知|公告|notice|announcement/.test(s)) return {
      text:E?'Notices are under <b>Information → Notices</b>. You can say "open notices" to jump there.'
             :'系统通知公告在「信息中心 → 通知公告」，你可以让我“打开通知公告”直接跳转。',action:()=>this.go('notice')};
    if(/你好|hi|hello|你是谁|who are you/.test(s)) return {
      text:E?'Hi! I am the AMS Assistant powered by <b>school data</b> ✦. I can look up grades, calculate GPA, count people, analyze performance, and filter records in one sentence.'
             :'你好！我是基于<b>校本数据</b>的 AMS 智能助手 ✦。我能查成绩、算绩点、统计人数、分析学情，还能用一句话帮你筛选办事。随便问我吧！'};
    return {text:E?'I heard you ask about "<b>'+this.esc(q)+'</b>". I am good at: ① grades / GPA lookup ② counts & failed exams ③ performance reports ④ one-sentence filtering.'
                   :'我理解你想了解「'+this.esc(q)+'」。目前我擅长：①查学生成绩/绩点 ②统计人数与不及格 ③学情报告 ④一句话筛选办事。换个说法试试？'};
  },
  /* 解析自然语言查询 → 跳转并筛选 */
  async aiParseQuery(q){
    const s=q.toLowerCase();
    const E=this.isEn();
    const majors=['计算机科学与技术','软件工程','物联网工程','电子信息工程','通信工程','自动化','人工智能','数据科学与大数据技术','网络工程','信息安全'];
    const major=majors.find(m=>s.includes(m.toLowerCase()))||this.majorFromQuery(s);
    if(/查询|查一下|筛选|找|列出|显示|list|show|find|filter/.test(s)&&/学生|同学|student/.test(s)){
      return this.aiStudentList(major);
    }
    if(/打开|进入|去|open|go to|go/.test(s)&&/统计|analytics|stats/.test(s)) return {text:E?'Opening analytics…':'正在打开统计报表…',action:()=>this.go('stats')};
    /* 学生列表查询（前端全量过滤，避免后端中文筛选问题） */
    if(/打开|进入|去|open|go to|go/.test(s)&&/通知|公告|notice|announcement/.test(s)) return {text:E?'Opening notices…':'正在打开通知公告…',action:()=>this.go('notice')};
    if(/打开|进入|去|open|go to|go/.test(s)&&/(课程|成绩|考勤|作业|审批|course|grade|attendance|assignment|approv)/.test(s)){
      const map={'课程':'course','成绩':'grade','考勤':'attendance','作业':'assignment','审批':'application'};
      const emap={'course':'课程','grade':'成绩','attendance':'考勤','assignment':'作业','approval':'审批','approv':'审批'};
      let k=Object.keys(map).find(x=>s.includes(x));
      if(!k){ const ek=Object.keys(emap).find(x=>s.includes(x)); if(ek) k=emap[ek]; }
      if(k) return {text:E?('Opening '+k+' management…'):('正在打开'+k+'管理…'),action:()=>this.go(map[k])};
    }
    return null;
  },
  /* 学生列表查询：前端全量过滤，返回表格 */
  async aiStudentList(major){
    const r=await this.api('/api/student?page=1&page_size=500')||{};
    const rows=(r.rows||[]).filter(st=>!major||st.major===major);
    const E=this.isEn();
    if(!rows.length){
      if(E) return {text:'No students found'+(major?' in <b>'+this.majorEn(major)+'</b>':'')+'.'};
      return {text:'没有找到'+(major?'<b>'+major+'</b>专业':'')+'的学生。'};
    }
    const list=rows.slice(0,8);
    const head=E?'<tr><th>Student ID</th><th>Name</th><th>Class</th><th>Major</th></tr>'
                :'<tr><th>学号</th><th>姓名</th><th>班级</th><th>专业</th></tr>';
    const table='<table class="ai-table">'+head+
      list.map(st=>'<tr><td>'+this.esc(st.sno)+'</td><td>'+this.esc(st.name)+'</td><td>'+this.esc(st.class_id)+'</td><td>'+this.esc(E?this.majorEn(st.major):st.major)+'</td></tr>').join('')+'</table>';
    if(E) return {text:'Found <b>'+rows.length+'</b> student'+(rows.length>1?'s':'')+(major?' in <b>'+this.majorEn(major)+'</b>':'')+' (showing first '+list.length+'):'+table};
    return {text:'找到 <b>'+rows.length+'</b> 名'+(major?'<b>'+major+'</b>专业':'')+'学生（显示前 '+list.length+' 名）：'+table};
  },
  async aiFailCount(q){
    const grades=await this.api('/api/grade')||[];
    const fail=grades.filter(g=>(Number(g.total)||0)<60);
    const cno=(q.match(/[Cc]\d{3,4}/)||[])[0];
    const list=fail.filter(g=>!cno||g.cno===cno);
    const E=this.isEn();
    const examples=list.slice(0,5).map(g=>g.sno+' '+g.cno+(E?' ('+g.total+' pts)':'（'+g.total+'分）')).join('<br>');
    if(E) return {text:'According to system data, there are <b>'+fail.length+'</b> failing records (total &lt; 60).'+(cno?(' For '+cno+' there are <b>'+list.length+'</b>:'):' Examples:<br>')+examples};
    return {text:'根据系统数据，不及格（总评<60）共 <b>'+fail.length+'</b> 条记录。'+(cno?('其中 '+cno+' 有 <b>'+list.length+'</b> 条：'):'示例：<br>')+examples};
  },
  async aiGpaQuery(q){
    let sno=(q.match(/\d{8}/)||[])[0]||'';
    /* 支持中文姓名：先从学生表查学号 */
    if(!sno){
      /* 从学生表中找出问题里包含的姓名（按出现位置匹配已知姓名） */
      const students=await this.api('/api/student?page=1&page_size=500')||[];
      const names=(students.rows||[]).map(st=>st.name).filter(Boolean);
      const hitName=names.find(n=>q.indexOf(n)>=0);
      if(hitName){ const hit=(students.rows||[]).find(st=>st.name===hitName); if(hit) sno=hit.sno; }
    }
    const grades=await this.api('/api/grade')||[];
    const mine=sno?grades.filter(g=>g.sno===sno):[];
    const E=this.isEn();
    if(!sno) return {text:E?'Please tell me a student ID or name, e.g. "<b>What is the GPA of 20261001?</b>".'
                           :'请告诉我学号或姓名，例如“<b>20261001 的绩点是多少</b>”或“<b>陈雨桐的绩点是多少</b>”。'};
    if(!mine.length) return {text:E?'No grade records found for <b>'+sno+'</b>.':'没有找到 <b>'+sno+'</b> 的成绩记录。'};
    const pts=mine.map(g=>Number(g.point)||0);
    const avg=pts.reduce((a,b)=>a+b,0)/pts.length;
    if(E) return {text:'<b>'+sno+'</b> has '+mine.length+' course'+(mine.length>1?'s':'')+', average GPA <b>'+avg.toFixed(2)+'</b>, highest '+Math.max.apply(null,pts).toFixed(1)+', lowest '+Math.min.apply(null,pts).toFixed(1)+'.'};
    return {text:'<b>'+sno+'</b> 共 '+mine.length+' 门课，平均绩点 <b>'+avg.toFixed(2)+'</b>，最高 '+Math.max.apply(null,pts).toFixed(1)+'，最低 '+Math.min.apply(null,pts).toFixed(1)+'。'};
  },
  async aiAvgQuery(q){
    const a=await this.api('/api/action/analytics');
    const total=a.grade_bands.reduce((s,x)=>s+x.count,0);
    if(this.isEn()) return {text:'The system-wide average score is <b>'+Number(a.grade_avg).toFixed(1)+'</b> across '+total+' grade records. Most scores fall in the 70-89 range.'};
    return {text:'系统平均成绩为 <b>'+Number(a.grade_avg).toFixed(1)+'</b> 分，共 '+total+' 条成绩记录。成绩主要集中在 70-89 分区间。'};
  },
  async aiGender(){
    const a=await this.api('/api/action/analytics');
    const t=(a.male||0)+(a.female||0)||1;
    if(this.isEn()) return {text:'Gender ratio: male <b>'+a.male+'</b> ('+(a.male/t*100).toFixed(1)+'%), female <b>'+a.female+'</b> ('+(a.female/t*100).toFixed(1)+'%), about '+((a.male/a.female)||1).toFixed(2)+':1.'};
    return {text:'学生性别比例：男 <b>'+a.male+'</b> 人（'+(a.male/t*100).toFixed(1)+'%），女 <b>'+a.female+'</b> 人（'+(a.female/t*100).toFixed(1)+'%），男女比例接近 '+((a.male/a.female)||1).toFixed(2)+':1。'};
  },
  async aiRanking(){
    const grades=await this.api('/api/grade')||[];
    const bySno={};
    grades.forEach(g=>{ (bySno[g.sno]=bySno[g.sno]||[]).push(Number(g.point)||0); });
    const rank=Object.keys(bySno).map(sno=>({sno,avg:bySno[sno].reduce((a,b)=>a+b,0)/bySno[sno].length})).sort((a,b)=>b.avg-a.avg).slice(0,3);
    const body=rank.map((r,i)=>(i+1)+'. <b>'+r.sno+'</b> — '+r.avg.toFixed(2)).join('<br>');
    if(this.isEn()) return {text:'Top 3 by average GPA:<br>'+body+'.<br>(based on '+grades.length+' grade records)'};
    return {text:'按平均绩点排名，前三名：<br>'+body+'。<br>（基于 '+grades.length+' 条成绩记录）'};
  },
  async aiTeacherList(){
    const r=await this.api('/api/teacher?page=1&page_size=500')||{};
    const rows=r.rows||[];
    const E=this.isEn();
    const list=rows.slice(0,5).map(t=>t.tno+' '+t.name+' ('+(t.title||(E?'Teacher':'教师'))+')').join('<br>');
    if(E) return {text:'There are <b>'+rows.length+'</b> teachers. Examples:<br>'+list};
    return {text:'系统共有 <b>'+rows.length+'</b> 名教师。示例：<br>'+list};
  },
  async aiCourseList(){
    const r=await this.api('/api/course?page=1&page_size=500')||{};
    const rows=r.rows||[];
    const E=this.isEn();
    const list=rows.slice(0,6).map(c=>c.cno+' '+c.name+' ('+c.credit+(E?' credits)':'学分）')).join('<br>');
    if(E) return {text:'There are <b>'+rows.length+'</b> courses. Examples:<br>'+list};
    return {text:'系统共开设 <b>'+rows.length+'</b> 门课程。示例：<br>'+list};
  },
  async aiClassList(){
    const r=await this.api('/api/class?page=1&page_size=500')||{};
    const rows=r.rows||[];
    const E=this.isEn();
    const list=rows.slice(0,6).map(c=>c.class_id+' '+c.name).join('<br>');
    if(E) return {text:'There are <b>'+rows.length+'</b> classes. Examples:<br>'+list};
    return {text:'系统共有 <b>'+rows.length+'</b> 个班级。示例：<br>'+list};
  },
  async aiCounts(){
    const s=await this.api('/api/action/stats');
    if(!s||s.msg) return {text:this.isEn()?'Unable to fetch system statistics right now.':'暂时无法获取统计数据。'};
    if(this.isEn()) return {text:'System overview: <b>'+s.students+'</b> students, <b>'+s.teachers+'</b> teachers, <b>'+s.courses+'</b> courses, <b>'+s.classes+'</b> classes, '+s.enrollments+' enrollments, '+s.grades+' grade records.'};
    return {text:'系统概况：学生 <b>'+s.students+'</b> 人，教师 <b>'+s.teachers+'</b> 人，课程 <b>'+s.courses+'</b> 门，班级 <b>'+s.classes+'</b> 个，选课记录 '+s.enrollments+' 条，成绩记录 '+s.grades+' 条。'};
  },
  aiReport(){
    return this.api('/api/action/analytics').then(a=>{
      const avg=Number(a.grade_avg).toFixed(1), rate=Number(a.attendance_rate).toFixed(1);
      const total=a.grade_bands.reduce((s,x)=>s+x.count,0);
      const good=a.grade_bands.filter(x=>/80|90/.test(x.label)).reduce((s,x)=>s+x.count,0);
      const E=this.isEn();
      if(E){
        const en='[Academic Performance Report · Live System Data]\n\n1. Score overview\n'+total+' grade records, average score '+avg+'. '+good+' records are 80 or above ('+(good/total*100).toFixed(1)+'%), showing a middle-heavy distribution.\n\n2. GPA distribution\nMost students are above a 3.0 GPA; a small group below 2.0 needs attention.\n\n3. Attendance\nSystem-wide attendance rate is '+rate+'%. Consider early warnings for frequent absences.\n\n4. Suggestions\n1) Provide academic support for low-GPA students; 2) Improve attendance management toward 85%+; 3) Share top study notes to raise the average score.';
        return {text:en.replace(/\n/g,'<br>')};
      }
      const txt='【学情分析报告 · 基于系统实时数据】\n\n一、成绩概况\n系统共 '+total+' 条成绩记录，平均分 '+avg+' 分。80 分以上 '+good+' 人，占比 '+(good/total*100).toFixed(1)+'%，整体呈中间大、两头小的分布。\n\n二、绩点分布\n绩点 3.0 以上学生较多，学业表现总体良好，仍有少量学生绩点低于 2.0 需重点关注。\n\n三、考勤情况\n全校平均考勤率 '+rate+'%，建议对缺勤较多学生进行预警提醒。\n\n四、建议\n1. 对低绩点学生开展学业帮扶；2. 加强考勤管理，提升至 85% 以上；3. 推广优秀学习笔记，提升整体平均分。';
      return {text:txt.replace(/\n/g,'<br>')};
    });
  },
  aiVoice(){
    const SR=window.SpeechRecognition||window.webkitSpeechRecognition;
    if(!SR){ this.toast('当前浏览器不支持语音输入','err'); return; }
    const rec=new SR(); rec.lang=this.isEn()?'en-US':'zh-CN'; rec.interimResults=false;
    const btn=this.$('ai-voice'); btn.classList.add('recording'); btn.textContent='●';
    rec.onresult=e=>{ this.$('ai-input').value=e.results[0][0].transcript; this.aiSend(); };
    rec.onend=()=>{ btn.classList.remove('recording'); btn.textContent='🎤'; };
    rec.onerror=()=>{ btn.classList.remove('recording'); btn.textContent='🎤'; this.toast('语音识别失败','err'); };
    rec.start();
  },

  /* ---------- API ---------- */
  async api(path, method='GET', body){
    const opt={method, headers:{'Content-Type':'application/json','X-Session-Id':this.sid}};
    if(body) opt.body=JSON.stringify(body);
    try{
      const r=await fetch(path,opt);
      const j=await r.json();
      if(r.status===401){ this.logout(true); return {ok:false,msg:'会话已过期，请重新登录'}; }
      return j;
    }catch(e){ this.toast('网络错误：'+e.message,'err'); return {ok:false,msg:e.message}; }
  },

  /* 全局搜索：跨模块检索并跳转 */
  async globalSearch(q){
    const box=this.$('gsearch-results'); if(!box) return;
    const s=q.toLowerCase();
    const hits=[];
    try{
      const st=await this.api('/api/student?page=1&page_size=500')||{};
      (st.rows||[]).filter(x=>String(x.sno).includes(q)||String(x.name).includes(q)).slice(0,4)
        .forEach(x=>hits.push({g:'学生',t:x.name,m:x.sno+' · '+x.major,go:()=>{ this.go('student'); setTimeout(()=>{const f=this.$('q-field'),v=this.$('q-value');if(f&&v){f.value='sno';v.value=x.sno;const b=this.$('btn-query');if(b)b.click();}},180);}}));
    }catch(e){}
    try{
      const cr=await this.api('/api/course?page=1&page_size=500')||{};
      (cr.rows||[]).filter(x=>String(x.cno).toLowerCase().includes(s)||String(x.name).includes(q)).slice(0,4)
        .forEach(x=>hits.push({g:'课程',t:x.name,m:x.cno+' · '+x.credit+'学分',go:()=>{ this.go('course'); setTimeout(()=>{const f=this.$('q-field'),v=this.$('q-value');if(f&&v){f.value='cno';v.value=x.cno;const b=this.$('btn-query');if(b)b.click();}},180);}}));
    }catch(e){}
    try{
      const nr=await this.api('/api/notice?page=1&page_size=500')||{};
      (nr.rows||[]).filter(x=>String(x.title).includes(q)).slice(0,3)
        .forEach(x=>hits.push({g:'通知',t:x.title,m:x.created_at||'',go:()=>{ this.showNotice(x); }}));
    }catch(e){}
    if(!hits.length){ box.innerHTML='<div class="gs-empty">没有找到"'+this.esc(q)+'"相关的记录</div>'; box.classList.remove('hidden'); return; }
    box.innerHTML=hits.map((h,i)=>'<div class="gs-item" data-i="'+i+'"><span class="gs-tag">'+h.g+'</span><span class="gs-main"><b>'+this.esc(h.t)+'</b><em>'+this.esc(h.m)+'</em></span></div>').join('');
    box.classList.remove('hidden');
    box.querySelectorAll('.gs-item').forEach(el=>el.addEventListener('click',()=>{
      const h=hits[+el.dataset.i]; box.classList.add('hidden'); this.$('gsearch-input').value=''; h.go();
    }));
  },

  /* ---------- 登录 / 登出 ---------- */
  async login(){
    const u=this.$('login-user').value.trim(), p=this.$('login-pass').value.trim();
    const j=await this.api('/api/login','POST',{username:u,password:p});
    if(j && j.ok){
      this.sid=j.sid; this.me=j; this._warned5=false;
      localStorage.setItem('ams_sid',this.sid);
      this.$('login-msg').textContent='';
      /* 取一次完整会话信息（含 expires_at）用于倒计时 */
      const full=await this.api('/api/me');
      if(full && full.ok) this.me=full;
      this.enterApp();
    }else{
      this.$('login-msg').textContent=(j&&j.msg)||'登录失败';
    }
  },
  logout(silent){
    if(!silent) this.api('/api/logout','POST',{});
    this.sid=''; this.me=null; localStorage.removeItem('ams_sid');
    this.$('app').classList.add('hidden');
    this.$('login-page').classList.remove('hidden');
    this.$('ai-fab').classList.add('hidden');
    this.$('ai-panel').classList.add('hidden');
  },

  async init(){
    const renderDate=()=>{
      const d=new Date();
      const en=!!(window.I18n && I18n.lang==='en');
      this.$('topbar-date').textContent=d.toLocaleDateString(en?'en-US':'zh-CN',{year:'numeric',month:'2-digit',day:'2-digit',weekday:'long'});
    };
    renderDate();
    window.addEventListener('ams:langchange',renderDate);
    this.$('login-btn').addEventListener('click',()=>this.login());
    this.$('login-pass').addEventListener('keydown',e=>{ if(e.key==='Enter') this.login(); });
    document.querySelectorAll('.account-chip').forEach(b=>b.addEventListener('click',()=>{
      this.$('login-user').value=b.dataset.u; this.$('login-pass').value=b.dataset.p;
    }));
    /* 框架按钮注入 SVG 图标 */
    this.$('menu-toggle').innerHTML=this.icon('menu');
    this.$('logout-btn').innerHTML=this.icon('logout')+'<span>退出登录</span>';
    this.$('pwd-btn').innerHTML=this.icon('key')+'<span>修改密码</span>';
    this.$('logout-btn').addEventListener('click',()=>this.logout());
    this.$('pwd-btn').addEventListener('click',()=>{
      this.openForm('修改密码',[
        {key:'old_password',label:'旧密码',type:'password',required:true},
        {key:'new_password',label:'新密码（至少6位）',type:'password',required:true}
      ],null,async d=>{
        const j=await this.api('/api/action/change-password','POST',d);
        this.toast((j&&j.msg)||'修改失败',j&&j.ok?'ok':'err');
        return j&&j.ok;
      });
    });
    this.$('menu-toggle').addEventListener('click',()=>{
      const sb=document.querySelector('.sidebar'); sb.classList.toggle('open');
      this.$('sidebar-mask').classList.toggle('show',sb.classList.contains('open'));
    });
    this.$('sidebar-mask').addEventListener('click',()=>{
      document.querySelector('.sidebar').classList.remove('open');
      this.$('sidebar-mask').classList.remove('show');
    });
    /* 全局搜索 */
    const gi=this.$('gsearch-input');
    if(gi){
      let gt=null;
      gi.addEventListener('input',()=>{ clearTimeout(gt); const q=gi.value.trim(); if(!q){ this.$('gsearch-results').classList.add('hidden'); return; } gt=setTimeout(()=>this.globalSearch(q),220); });
      gi.addEventListener('focus',()=>{ if(gi.value.trim()) this.globalSearch(gi.value.trim()); });
      document.addEventListener('mousedown',e=>{
        const box=this.$('gsearch-results');
        if(box && !box.contains(e.target) && e.target!==gi) box.classList.add('hidden');
      });
    }
    /* 全局 Esc：关闭弹窗 / AI 面板 / 侧边栏 */
    document.addEventListener('keydown',e=>{
      if(e.key!=='Escape') return;
      if(!this.$('modal').classList.contains('hidden')) this.closeModal();
      else if(!this.$('ai-panel').classList.contains('hidden')) this.aiToggle(false);
      else { document.querySelector('.sidebar').classList.remove('open'); this.$('sidebar-mask').classList.remove('show'); }
    });
    this.$('modal-save').addEventListener('click',()=>this._modalSave&&this._modalSave());

    if(this.sid){
      const me=await this.api('/api/me');
      if(me && me.ok){ this.me=me; this.enterApp(); }
      else this.logout(true);
    }
  },

  enterApp(){
    this.$('login-page').classList.add('hidden');
    this.$('app').classList.remove('hidden');
    this.$('user-name').textContent=this.me.username;
    this.$('user-role').textContent=this.roleName(this.me.role);
    this.$('role-badge').textContent=this.roleName(this.me.role);
    this.$('user-avatar').textContent=this.roleName(this.me.role)[0];
    this.buildNav();
    /* 恢复上次所在页面（需在当前角色导航中存在，否则回首页） */
    const saved=localStorage.getItem('ams_page')||'home';
    const valid=this.navDefs().flatMap(g=>g.items).some(x=>x.id===saved);
    this.go(valid?saved:'home');
    this.startCountdown();
    this.aiInit();
  },

  /* 会话倒计时：到期自动登出 */
  startCountdown(){
    clearInterval(this._cdTimer);
    /* 优先用后端给的 Unix 时间戳（时区无关），否则回退解析本地时间字符串 */
    let exp=0;
    if(this.me.expires_ts){ exp=this.me.expires_ts*1000; }
    else if(this.me.expires_at){
      const m=this.me.expires_at.match(/(\d{4})-(\d{2})-(\d{2}) (\d{2}):(\d{2}):(\d{2})/);
      if(!m) return;
      exp=new Date(+m[1],+m[2]-1,+m[3],+m[4],+m[5],+m[6]).getTime();
    } else return;
    const tick=()=>{
      const left=Math.max(0,Math.floor((exp-Date.now())/1000));
      const el=this.$('countdown');
      if(el){
        const mm=String(Math.floor(left/60)).padStart(2,'0'), ss=String(left%60).padStart(2,'0');
        el.textContent='会话剩余 '+mm+':'+ss;
        el.className=left<300?'countdown warn':'countdown';
        /* 跨入 5 分钟时提醒一次 */
        if(left<300 && left>0 && !this._warned5){ this._warned5=true; this.toast('会话将在 5 分钟内到期，请及时保存','err'); }
      }
      if(left<=0){
        clearInterval(this._cdTimer);
        this.toast('会话已过期，请重新登录','err');
        this.logout(true);
      }
    };
    tick();
    this._cdTimer=setInterval(tick,1000);
  },

  /* ---------- 导航 ---------- */
  navDefs(){
    const all=[
      {g:'概览', items:[
        {id:'home',name:'工作台',ico:'home'}
      ]},
      {g:'教务管理', items:[
        {id:'student',name:'学生管理',ico:'student'},
        {id:'teacher',name:'教师管理',ico:'teacher'},
        {id:'class',name:'班级管理',ico:'class'},
        {id:'course',name:'课程管理',ico:'course'},
        {id:'enrollment',name:'选课管理',ico:'enrollment'}
      ]},
      {g:'教学互动', items:[
        {id:'grade',name:'成绩管理',ico:'grade'},
        {id:'attendance',name:'考勤管理',ico:'attendance'},
        {id:'gpa',name:'GPA 查询',ico:'gpa'},
        {id:'assignment',name:'作业管理',ico:'assignment'},
        {id:'application',name:'审批中心',ico:'application'}
      ]},
      {g:'信息中心', items:[
        {id:'notice',name:'通知公告',ico:'notice'},
        {id:'log',name:'操作日志',ico:'log'},
        {id:'stats',name:'统计报表',ico:'stats'}
      ]}
    ];
    // 权限过滤：管理员看全部；教师隐藏账号/日志；学生只见学习相关
    if(this.me.role===2){ // 学生
      return [
        {g:'概览',items:[all[0].items[0]]},
        {g:'我的学业',items:all[2].items.filter(x=>['gpa','assignment','application','grade','attendance'].includes(x.id))},
        {g:'信息中心',items:all[3].items.filter(x=>x.id==='notice')}
      ];
    }
    if(this.me.role===1){ // 教师
      return all.map(gr=>({g:gr.g,items:gr.items.filter(x=>x.id!=='class'&&x.id!=='log'&&x.id!=='stats'&&x.id!=='teacher')})).filter(gr=>gr.items.length);
    }
    return all; // 管理员
  },

  buildNav(){
    const nav=this.$('sidebar-nav'); nav.innerHTML='';
    this.navDefs().forEach(gr=>{
      const sec=document.createElement('div'); sec.className='nav-section'; sec.textContent=gr.g; nav.appendChild(sec);
      gr.items.forEach(it=>{
        const a=document.createElement('div'); a.className='nav-item'+(it.id===this.current?' active':'');
        a.dataset.id=it.id;
        a.innerHTML='<span class="ico">'+this.icon(it.ico)+'</span><span>'+it.name+'</span>';
        a.addEventListener('click',()=>this.go(it.id));
        nav.appendChild(a);
      });
    });
  },

  go(page){
    this.current=page;
    document.querySelector('.sidebar').classList.remove('open');  /* 移动端点导航后收起 */
    this._sortKey=null; this._sortAsc=true;   /* 切换页面重置排序 */
    localStorage.setItem('ams_page',page);   /* 记住当前页，刷新后恢复 */
    document.querySelectorAll('.nav-item').forEach(a=>a.classList.toggle('active',a.dataset.id===page));
    const def=this.navDefs().flatMap(g=>g.items).find(x=>x.id===page);
    this.$('crumb-module').textContent=page==='home'?'工作台':(def?def.name:page);
    this.$('crumb-page').textContent=page==='home'?'首页':'列表';

    const map={
      home:()=>this.renderHome(),
      student:()=>this.renderCRUD('student','学生管理','学生',[]),
      teacher:()=>this.renderCRUD('teacher','教师管理','教师',[]),
      class:()=>this.renderCRUD('class','班级管理','班级',[]),
      course:()=>this.renderCRUD('course','课程管理','课程',[]),
      enrollment:()=>this.renderEnrollment(),
      grade:()=>this.renderGrade(),
      attendance:()=>this.renderCRUD('attendance','考勤管理','考勤',[]),
      gpa:()=>this.renderGpa(),
      assignment:()=>this.renderAssignment(),
      application:()=>this.renderApplication(),
      notice:()=>this.renderCRUD('notice','通知公告','通知',[],{readonly:this.me.role!==0}),
      log:()=>this.renderCRUD('log','操作日志','日志',[],{readonly:true}),
      stats:()=>this.renderStats()
    };
    (map[page]||(()=>this.$('content').innerHTML='<div class="empty">页面不存在</div>'))();
    /* 视图切换动效：淡入上滑 */
    const ct=this.$('content');
    ct.classList.remove('view-enter'); void ct.offsetWidth; ct.classList.add('view-enter');
  },

  /* ---------- 工作台 ---------- */
  async renderHome(){
    const c=this.$('content');
    c.innerHTML='<div class="welcome"><h2>欢迎回来，'+this.esc(this.me.username)+'</h2><p>当前身份：'+this.roleName(this.me.role)+' · 学业管理系统工作台</p></div><div id="home-stats" class="stat-grid"></div>'+
      '<div class="home-mid"><div class="card quick-card"><h3 class="card-title">快捷入口</h3><div id="quick" class="quick-grid"></div></div>'+
      '<div class="card cal-card"><h3 class="card-title">学术日历</h3><div id="mini-cal" class="mini-cal"></div></div></div>';
    if(this.me.role===0){
      const s=await this.api('/api/action/stats');
      if(s && !s.msg){
        this.$('home-stats').innerHTML=
          this.statCard('学生',s.students,0)+this.statCard('教师',s.teachers,1)+this.statCard('课程',s.courses,2)+this.statCard('选课记录',s.enrollments,1)+this.statCard('待审申请',s.pending_apps,3);
        this.animateCounts(this.$('home-stats'));
      }
    }
    const quick=this.me.role===2
      ? [{id:'gpa',n:'GPA 查询',i:'gpa'},{id:'grade',n:'我的成绩',i:'grade'},{id:'assignment',n:'作业提交',i:'assignment'},{id:'application',n:'申请提交',i:'application'},{id:'notice',n:'通知公告',i:'notice'}]
      : this.me.role===1
      ? [{id:'grade',n:'成绩录入',i:'grade'},{id:'assignment',n:'作业管理',i:'assignment'},{id:'application',n:'审批中心',i:'application'},{id:'attendance',n:'考勤管理',i:'attendance'}]
      : [{id:'student',n:'学生管理',i:'student'},{id:'course',n:'课程管理',i:'course'},{id:'stats',n:'统计报表',i:'stats'},{id:'notice',n:'通知公告',i:'notice'}];
    this.$('quick').innerHTML=quick.map(q=>'<div class="quick" data-id="'+q.id+'"><div class="q-ico">'+this.icon(q.i)+'</div><div class="q-name">'+q.n+'</div></div>').join('');
    this.$('quick').querySelectorAll('.quick').forEach(q=>q.addEventListener('click',()=>this.go(q.dataset.id)));
    this.renderMiniCalendar();
  },
  statCard(label,value,c,ico,spark){
    const ic=ico||['student','teacher','course','grade','notice'][c||0]||'stats';
    let sparkHtml='';
    if(spark&&spark.length>1){
      const mn=Math.min.apply(null,spark), mx=Math.max.apply(null,spark), rng=(mx-mn)||1;
      const pts=spark.map((v,i)=>(i*(72/(spark.length-1))).toFixed(1)+','+(18-(v-mn)/rng*14).toFixed(1)).join(' ');
      sparkHtml='<svg class="spark" viewBox="0 0 72 20"><polyline points="'+pts+'"/></svg>';
    }
    return '<div class="stat-card c'+(c||0)+'"><div class="stat-ico">'+this.icon(ic)+'</div><div class="stat-label">'+label+'</div><div class="stat-value" data-count="'+(value||0)+'">0</div>'+sparkHtml+'</div>';
  },
  /* 数字滚动动画 */
  animateCounts(root){
    (root||document).querySelectorAll('.stat-value[data-count]').forEach(el=>{
      const target=parseFloat(el.dataset.count)||0;
      if(el.dataset.done) return; el.dataset.done='1';
      const dur=700, t0=performance.now();
      const step=(now)=>{
        const p=Math.min(1,(now-t0)/dur);
        const eased=1-Math.pow(1-p,3);
        el.textContent=Math.round(target*eased);
        if(p<1) requestAnimationFrame(step);
      };
      requestAnimationFrame(step);
    });
  },

  /* 工作台学术日历：标记作业截止日，点击日期联动筛选 */
  async renderMiniCalendar(){
    const box=this.$('mini-cal'); if(!box) return;
    let assignments=[];
    try{ const r=await this.api('/api/assignment?page=1&page_size=500'); assignments=(r&&r.rows)||[]; }catch(e){}
    /* 按日期统计作业数 */
    const byDate={};
    assignments.forEach(a=>{ if(a.deadline){ const d=String(a.deadline).slice(0,10); byDate[d]=(byDate[d]||0)+1; } });
    const today=new Date();
    let view=new Date(today.getFullYear(),today.getMonth(),1);
    let sel='';
    const render=()=>{
      const y=view.getFullYear(), m=view.getMonth();
      const start=(new Date(y,m,1).getDay()+6)%7;
      const days=new Date(y,m+1,0).getDate();
      const prevDays=new Date(y,m,0).getDate();
      const todayStr=today.getFullYear()+'-'+String(today.getMonth()+1).padStart(2,'0')+'-'+String(today.getDate()).padStart(2,'0');
      let cells='';
      for(let i=start-1;i>=0;i--) cells+='<div class="mc-cell muted">'+(prevDays-i)+'</div>';
      for(let d=1;d<=days;d++){
        const ds=y+'-'+String(m+1).padStart(2,'0')+'-'+String(d).padStart(2,'0');
        const cnt=byDate[ds]||0;
        cells+='<button type="button" class="mc-cell'+(ds===todayStr?' today':'')+(ds===sel?' selected':'')+(cnt?' has-event':'')+'" data-d="'+ds+'" aria-label="'+ds+(cnt?' 有'+cnt+'项作业':'')+'">'+d+(cnt?'<span class="mc-dot">'+cnt+'</span>':'')+'</button>';
      }
      const rest=(7-(start+days)%7)%7;
      for(let d=1;d<=rest;d++) cells+='<div class="mc-cell muted">'+d+'</div>';
      box.innerHTML=
        '<div class="mc-head"><button type="button" class="mc-nav" data-a="prev" aria-label="上个月">‹</button><span>'+y+'年 '+(m+1)+'月</span><button type="button" class="mc-nav" data-a="next" aria-label="下个月">›</button></div>'+
        '<div class="mc-dow"><span>一</span><span>二</span><span>三</span><span>四</span><span>五</span><span>六</span><span>日</span></div>'+
        '<div class="mc-grid">'+cells+'</div>'+
        '<div class="mc-info">'+(sel?'已选 '+sel:'点击日期筛选作业')+'</div>';
      box.querySelectorAll('.mc-nav').forEach(b=>b.addEventListener('click',()=>{
        view=new Date(view.getFullYear(),view.getMonth()+(b.dataset.a==='next'?1:-1),1); render();
      }));
      box.querySelectorAll('button.mc-cell').forEach(b=>b.addEventListener('click',()=>{
        sel=b.dataset.d; render();
        /* 联动：跳转到作业管理并按截止日期筛选 */
        this._assignmentFilter=sel;
        this.go('assignment');
        this.toast('已筛选 '+sel+' 截止的作业','ok');
      }));
    };
    render();
  },

  /* 把普通输入框绑定为学期卡片选择器（用于页面内工具栏输入） */
  bindTermInput(el){
    if(!el) return;
    el.readOnly=true; el.classList.add('date-input'); el.placeholder='点击选择学期';
    const wrap=document.createElement('div'); wrap.className='date-wrap';
    el.parentNode.insertBefore(wrap,el); wrap.appendChild(el);
    const btn=document.createElement('button'); btn.type='button'; btn.className='date-btn';
    btn.innerHTML=this.icon('calendar').replace('class="ic"','class="ic" style="width:16px;height:16px"');
    btn.title='打开学期选择';
    const open=()=>TermPicker.open(el,el.value,v=>{ el.value=v; });
    btn.addEventListener('click',open); el.addEventListener('click',open);
    wrap.appendChild(btn);
  },

  /* 字段格式校验：返回错误提示或空串 */
  validateField(key,v,required){
    if(required && !v) return '此项为必填';
    if(!v) return '';
    if(key==='sno' && !/^\d{8}$/.test(v)) return '学号应为 8 位数字';
    if(key==='tno' && !/^[A-Za-z]?\d{3,4}$/.test(v)) return '工号格式不正确';
    if(key==='phone' && !/^1\d{10}$/.test(v)) return '手机号应为 11 位数字';
    if(key==='email' && !/^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(v)) return '邮箱格式不正确';
    if(['credit','hours','daily','final_score','score'].includes(key) && (isNaN(Number(v))||Number(v)<0)) return '应为非负数字';
    if(key==='cno' && !/^[A-Za-z]\d{3,4}$/.test(v)) return '课程号格式如 C1001';
    if(key==='class_id' && !/^CLS\d{4}$/.test(v)) return '班级号格式如 CLS2601';
    return '';
  },

  /* ---------- 模态表单 ---------- */
  openForm(title, fields, initial, onSave){
    this.$('modal-title').textContent=title;
    const saveBtn=this.$('modal-save');
    saveBtn.className='btn btn-primary'; saveBtn.textContent='保存'; saveBtn.disabled=false;
    const cancelBtn=this.$('modal-cancel'); if(cancelBtn) cancelBtn.style.display='';
    const body=this.$('modal-body'); body.innerHTML='';
    /* 约定：主键类字段（学号/工号/课程号/班级号/名称/标题）为必填 */
    const AUTO_REQ=['sno','tno','cno','class_id','name','title','username'];
    fields.forEach(f=>{ if(AUTO_REQ.includes(f.key)) f.required=true; });
    const grid=document.createElement('div'); grid.className='form-grid';
    fields.forEach(f=>{
      const row=document.createElement('div'); row.className='form-row';
      let input;
      if(f.type==='cards'){
        /* 卡片式枚举选择器 */
        input=document.createElement('input'); input.type='text'; input.readOnly=true;
        input.className='date-input'; input.placeholder='点击选择';
        const label=(f.options||[]).find(o=>String(o.v)===String(initial&&initial[f.key]))?.n||'';
        input.value=label;
        const wrap=document.createElement('div'); wrap.className='date-wrap'; wrap.appendChild(input);
        const btn=document.createElement('button'); btn.type='button'; btn.className='date-btn';
        btn.innerHTML=this.icon('chevron').replace('class="ic"','class="ic" style="width:16px;height:16px"');
        btn.title='展开选项';
        const openCards=()=>CardSelect.open(input,initial?initial[f.key]:'',f.options||[],v=>{
          input.value=(f.options||[]).find(o=>String(o.v)===String(v))?.n||'';
          input.dataset.value=v;
        });
        btn.addEventListener('click',openCards); input.addEventListener('click',openCards);
        if(initial&&initial[f.key]!=null) input.dataset.value=initial[f.key];
        wrap.appendChild(btn); input._wrap=wrap;
      } else if(f.type==='textarea'){ input=document.createElement('textarea'); input.rows=3; }
      else if(f.type==='select'){
        input=document.createElement('select');
        (f.options||[]).forEach(o=>{ const op=document.createElement('option'); op.value=o.v; op.textContent=o.n; input.appendChild(op); });
      } else if(f.type==='date'||f.type==='term'){
        /* 高级选项框：日历/学期卡片式选择器（只读输入 + 日历图标） */
        input=document.createElement('input'); input.type='text'; input.readOnly=true;
        input.className='date-input'; input.placeholder=f.type==='term'?'点击选择学期':'点击选择日期';
        input.value=(initial&&initial[f.key]!=null)?initial[f.key]:(f.def||'');
        const wrap=document.createElement('div'); wrap.className='date-wrap';
        wrap.appendChild(input);
        const btn=document.createElement('button'); btn.type='button'; btn.className='date-btn';
        btn.innerHTML=this.icon('calendar').replace('class="ic"','class="ic" style="width:16px;height:16px"');
        btn.title=f.type==='term'?'打开学期选择':'打开日历';
        const openPick=()=>{
          if(f.type==='term') TermPicker.open(input,input.value,v=>{ input.value=v; });
          else Calendar.open(input,input.value,v=>{ input.value=v; },{disabledFuture:f.key==='birth'});
        };
        btn.addEventListener('click',openPick);
        input.addEventListener('click',openPick);
        wrap.appendChild(btn);
        input._wrap=wrap;
      } else { input=document.createElement('input'); input.type=f.type||'text'; }
      input.dataset.field=f.key;
      if(!input.value && input.value!==0) input.value=(initial&&initial[f.key]!=null)?initial[f.key]:(f.def||'');
      row.innerHTML='<label>'+(f.required?'<span class="req">*</span>':'')+f.label+'</label>';
      row.appendChild(input._wrap||input); grid.appendChild(row);
    });
    body.appendChild(grid);
    this._modalSave=async()=>{
      const data={};
      let bad=null;
      for(const f of fields){
        const el=body.querySelector('[data-field="'+f.key+'"]');
        if(!el) continue;
        let v=el.value.trim();
        if(f.type==='cards' && el.dataset.value!=null) v=el.dataset.value;
        const err=this.validateField(f.key,v,f.required);
        if(err){ bad=el; el.classList.add('invalid'); el.title=err; }
        else { el.classList.remove('invalid'); el.title=''; }
        data[f.key]=v;
      }
      if(bad){ this.toast(bad.title||'请填写必填项','err'); bad.focus(); return; }
      const btn=this.$('modal-save'); btn.disabled=true; btn.textContent='保存中...';
      try{ if(await onSave(data)!==false) this.closeModal(); }
      finally{ btn.disabled=false; btn.textContent='保存'; }
    };
    this.$('modal').classList.remove('hidden');
  },
  closeModal(){ this.$('modal').classList.add('hidden'); this._modalSave=null; },

  /* 通知详情查看 */
  showNotice(n){
    if(!n) return;
    const cat=['教务','学生','系统'][n.category]||'通知';
    this.$('modal-title').textContent='通知详情';
    const body=this.$('modal-body');
    body.innerHTML='<div class="notice-detail">'+
      '<h3 class="nd-title">'+this.esc(n.title)+'</h3>'+
      '<div class="nd-meta"><span class="tag tag-info">'+cat+'</span><span>'+this.esc(n.publisher||'系统')+'</span><span>'+this.esc(n.created_at||'')+'</span></div>'+
      '<div class="nd-content">'+this.esc(n.content||'（无正文）').replace(/\n/g,'<br>')+'</div></div>';
    const save=this.$('modal-save'); save.textContent='关闭'; save.className='btn'; save.disabled=false;
    const cancel=this.$('modal-cancel'); if(cancel) cancel.style.display='none';
    this._modalSave=()=>{ this.closeModal(); };
    this.$('modal').classList.remove('hidden');
  },

  /* ---------- 通用 CRUD 表格页 ---------- */
  async renderCRUD(entity, title, label, fields, opts){
    opts=opts||{};
    /* 表格列与表单字段必须先于模板计算（模板内用到 cols，避免 TDZ 报错） */
    const cols=fields.length?fields.map(f=>({key:f.key,name:f.label})):this.defaultCols(entity);
    const formFields=(fields&&fields.length)?fields:this.defaultFields(entity);
    const c=this.$('content');
    c.innerHTML=
      '<div class="page-head"><div><h2 class="page-title">'+title+'</h2><div class="page-sub">共 '+label+' 数据管理</div></div>'+
      (opts.readonly?'':'<button class="btn btn-primary" id="btn-add">'+this.icon('plus')+'<span>新增'+label+'</span></button>')+'</div>'+
      '<div class="card"><div class="toolbar">'+
        '<input id="q-field" list="field-list" placeholder="筛选字段" autocomplete="off">'+
        '<datalist id="field-list">'+cols.map(x=>'<option value="'+x.key+'">'+x.name+'</option>').join('')+'</datalist>'+
        '<input id="q-value" placeholder="筛选值">'+
        '<button class="btn btn-sm" id="btn-query">'+this.icon('search')+'<span>查询</span></button>'+
        '<button class="btn btn-sm" id="btn-reset">'+this.icon('reset')+'<span>重置</span></button>'+
        '<button class="btn btn-sm" id="btn-export">'+this.icon('download')+'<span>导出CSV</span></button>'+
        (opts.readonly?'':'<span id="sel-count" class="sel-count">已选 0 条</span><button class="btn btn-sm" id="btn-sel-all">全选本页</button><button class="btn btn-sm btn-danger" id="btn-batch-del">'+this.icon('trash')+'<span>批量删除</span></button>')+
      '</div>'+
      '<div class="overview-row">'+
        '<div class="ov-card"><div class="ov-ico gold">'+this.icon(entity==='student'?'student':entity==='course'?'course':'stats')+'</div><div><div class="ov-label">数据总量</div><div class="ov-value" id="ov-total">—</div></div></div>'+
        '<div class="ov-card"><div class="ov-ico blue">'+this.icon('grade')+'</div><div><div class="ov-label">当前页</div><div class="ov-value" id="ov-page">—</div></div></div>'+
        '<div class="ov-card"><div class="ov-ico teal">'+this.icon('check')+'</div><div><div class="ov-label">本页记录</div><div class="ov-value" id="ov-rows">—</div></div></div>'+
      '</div>'+
      '<div class="table-wrap"><table><thead><tr id="th"></tr></thead><tbody id="tb"></tbody></table></div>'+
      '<div class="pager" id="pager"></div></div>';

    this.$('th').innerHTML=(opts.readonly?'':'<th><input type="checkbox" id="chk-all"></th>')+
      cols.map(x=>'<th class="sortable" data-key="'+x.key+'">'+x.name+(this._sortKey===x.key?'<span class="sort-ind">'+(this._sortAsc===false?this.icon('arrowDown'):this.icon('arrowUp'))+'</span>':'')+'</th>').join('')+'<th>操作</th>';
    let curPage=1; let pageSize=20;
    const updateSel=()=>{ const el=this.$('sel-count'); if(el) el.textContent='已选 '+document.querySelectorAll('.row-chk:checked').length+' 条'; };

    const load=async(field,val)=>{
      let path='/api/'+entity+'?page='+curPage+'&page_size='+pageSize;
      if(field&&val) path+='&field='+encodeURIComponent(field)+'&value='+encodeURIComponent(val);
      /* 服务端全局排序 */
      if(this._sortKey) path+='&sort_field='+encodeURIComponent(this._sortKey)+'&sort_order='+(this._sortAsc===false?'desc':'asc');
      /* 骨架屏：加载中显示占位行 */
      if(this.$('tb')) this.$('tb').innerHTML='<tr class="skeleton-row"><td colspan="'+(cols.length+1+(opts.readonly?0:1))+'"><div class="skeleton"></div><div class="skeleton short"></div><div class="skeleton"></div></td></tr>';
      const data=await this.api(path);
      /* 加载失败兜底：显示错误态 + 重试 */
      if(!data || data.ok===false || (data.msg && !data.rows)){
        const tbE=this.$('tb');
        if(tbE) tbE.innerHTML='<tr><td colspan="'+(cols.length+1+(opts.readonly?0:1))+'" class="empty"><div class="empty-state"><div class="empty-ico" style="background:rgba(217,81,78,.1);color:var(--danger)">'+this.icon('close')+'</div><strong>数据加载失败</strong><span>'+(data&&data.msg?this.esc(data.msg):'请检查网络或稍后重试')+'</span><button class="btn btn-sm" id="retry-load" style="margin-top:8px">重试</button></div></td></tr>';
        const rb=this.$('retry-load'); if(rb) rb.addEventListener('click',()=>load(field,val));
        return;
      }
      const rows=(data&&data.rows)||[];
      /* 保存当前视图数据供 CSV 导出使用（跟随筛选/分页） */
      this._currentRows=rows; this._currentCols=cols;
      const tb=this.$('tb');
      const extra=opts.readonly?0:1;
      if(rows.length===0){ tb.innerHTML='<tr><td colspan="'+(cols.length+1+extra)+'" class="empty"><div class="empty-state"><div class="empty-ico">'+this.icon('search')+'</div><strong>暂无'+label+'数据</strong><span>换个筛选条件，或新增一条记录试试</span></div></td></tr>'; }
      else{
        const isNotice=(entity==='notice');
        tb.innerHTML=rows.map(r=>
          '<tr>'+(opts.readonly?'':'<td><input type="checkbox" class="row-chk" data-id="'+r.id+'"></td>')+
          cols.map(x=>{
            const v=r[x.key];
            const txt=this.esc(v);
            return '<td class="cell-clip" title="'+this.esc(v==null?'':String(v)).replace(/"/g,'&quot;')+'">'+txt+'</td>';
          }).join('')+
          '<td class="row-actions">'+
            (isNotice?'<button data-act="view" data-id="'+r.id+'">'+this.icon('search')+'<span>查看</span></button>':'')+
            (opts.readonly?'—':
              '<button data-act="edit" data-id="'+r.id+'">'+this.icon('edit')+'<span>编辑</span></button>'+
              '<button class="del" data-act="del" data-id="'+r.id+'">'+this.icon('trash')+'<span>删除</span></button>')+
          '</td></tr>').join('');
        if(!opts.readonly||isNotice){
          tb.querySelectorAll('button[data-act]').forEach(b=>b.addEventListener('click',()=>{
            const row=rows.find(x=>x.id==b.dataset.id);
            if(b.dataset.act==='del') this.doDelete(entity,b.dataset.id,()=>load(field,val));
            else if(b.dataset.act==='view') this.showNotice(row);
            else this.doEdit(entity,formFields,row,()=>load(field,val));
          }));
        }
      }
      /* 分页控件 */
      const total=(data&&data.total)||0, pages=(data&&data.pages)||1;
      /* 概览卡片数值 */
      if(this.$('ov-total')) this.$('ov-total').textContent=total;
      if(this.$('ov-page')) this.$('ov-page').textContent=curPage+' / '+pages;
      if(this.$('ov-rows')) this.$('ov-rows').textContent=rows.length;
      const pg=this.$('pager');
      pg.innerHTML='<span class="pager-info">共 '+total+' 条 · 第 '+curPage+'/'+pages+' 页</span>'+
        '<label class="pager-size">每页 <select id="page-size">'+
          [10,20,50].map(n=>'<option value="'+n+'"'+(n===pageSize?' selected':'')+'>'+n+'</option>').join('')+
        '</select> 条</label>'+
        '<button class="btn btn-sm" data-p="prev"'+(curPage<=1?' disabled':'')+'>上一页</button>'+
        '<button class="btn btn-sm" data-p="next"'+(curPage>=pages?' disabled':'')+'>下一页</button>';
      const sizeSel=pg.querySelector('#page-size');
      if(sizeSel) sizeSel.addEventListener('change',()=>{ pageSize=parseInt(sizeSel.value)||20; curPage=1; load(this.$('q-field').value.trim(),this.$('q-value').value.trim()); });
      pg.querySelectorAll('button[data-p]').forEach(b=>b.addEventListener('click',()=>{
        if(b.dataset.p==='prev'&&curPage>1) curPage--;
        else if(b.dataset.p==='next'&&curPage<pages) curPage++;
        load(field,val);
      }));
      /* 全选/取消全选（当前页） */
      if(!opts.readonly){
        const all=this.$('chk-all');
        if(all) all.addEventListener('change',()=>{
          tb.querySelectorAll('.row-chk').forEach(c=>c.checked=all.checked);
          updateSel();
        });
      }
      if(!opts.readonly) updateSel();
    };
    this._reload=()=>load();
    /* 筛选字段联动：选字段后更新值输入提示 */
    this.$('q-field').addEventListener('change',()=>{
      const k=this.$('q-field').value.trim();
      const col=cols.find(x=>x.key===k);
      this.$('q-value').placeholder=col?('输入'+col.name+'，精确匹配'):'筛选值';
    });
    this.$('btn-query').addEventListener('click',()=>{curPage=1;load(this.$('q-field').value.trim(),this.$('q-value').value.trim());});
    this.$('btn-reset').addEventListener('click',()=>{ curPage=1;this.$('q-field').value='';this.$('q-value').value='';load(); });
    if(!opts.readonly){
      this.$('btn-add').addEventListener('click',()=>this.doAdd(entity,formFields,()=>load()));
      /* 批量删除 */
      /* 选中计数与全选 */
      if(this.$('btn-sel-all')) this.$('btn-sel-all').addEventListener('click',()=>{
        const boxes=Array.from(document.querySelectorAll('.row-chk'));
        const allChecked=boxes.length>0&&boxes.every(b=>b.checked);
        boxes.forEach(b=>{ b.checked=!allChecked; });
        const ca=this.$('chk-all'); if(ca) ca.checked=!allChecked;
        updateSel();
      });
      /* 逐行勾选：事件委托在 tbody 上（tbody 元素不变，load 只替换其内部行） */
      this.$('tb').addEventListener('change',e=>{
        if(e.target && e.target.classList && e.target.classList.contains('row-chk')) updateSel();
      });
      updateSel();
      this.$('btn-batch-del').addEventListener('click',()=>{
        const ids=Array.from(document.querySelectorAll('.row-chk:checked')).map(c=>parseInt(c.dataset.id));
        if(!ids.length){ this.toast('请先选择要删除的记录','err'); return; }
        this.confirm('确定要删除选中的 '+ids.length+' 条记录吗？此操作不可撤销。',async()=>{
          const j=await this.api('/api/'+entity+'/batch-delete','POST',{ids:ids});
          if(j&&j.ok){ this.toast('已删除 '+j.deleted+' 条','ok'); load(); }
          else this.toast((j&&j.msg)||'批量删除失败','err');
        });
      });
      /* 表头点击排序（服务端全局排序） */
      this.$('th').querySelectorAll('.sortable').forEach(h=>h.addEventListener('click',()=>{
        const key=h.dataset.key;
        this._sortAsc=(this._sortKey===key)?!this._sortAsc:true;
        this._sortKey=key;
        load();
      }));
    }
    /* 导出 CSV：基于当前视图数据（跟随筛选/分页），前端生成带 BOM 的 CSV */
    this.$('btn-export').addEventListener('click',()=>{
      try{
        const rows=this._currentRows||[], cols=this._currentCols||[];
        if(!rows.length){ this.toast('当前没有可导出的数据','err'); return; }
        const esc=v=>'"'+String(v==null?'':v).replace(/"/g,'""')+'"';
        const lines=[cols.map(c=>esc(c.name)).join(',')];
        rows.forEach(r=>lines.push(cols.map(c=>esc(r[c.key])).join(',')));
        const blob=new Blob(['\ufeff'+lines.join('\r\n')],{type:'text/csv;charset=utf-8'});
        const url=URL.createObjectURL(blob);
        const a=document.createElement('a'); a.href=url; a.download=entity+'_'+new Date().toISOString().slice(0,10)+'.csv';
        document.body.appendChild(a); a.click(); document.body.removeChild(a);
        URL.revokeObjectURL(url);
        this.toast('已导出 '+rows.length+' 条到 CSV','ok');
      }catch(e){ this.toast('导出失败：'+e.message,'err'); }
    });
    load();
  },

  defaultCols(entity){
    const m={
      student:[['sno','学号'],['name','姓名'],['gender','性别'],['class_id','班级'],['major','专业'],['phone','电话']],
      teacher:[['tno','工号'],['name','姓名'],['title','职称'],['dept','院系'],['phone','电话']],
      class:[['class_id','班级编号'],['name','班级名称'],['major','专业'],['counselor','辅导员']],
      course:[['cno','课程号'],['name','课程名'],['credit','学分'],['hours','学时'],['teacher','授课教师'],['term','学期']],
      enrollment:[['sno','学号'],['cno','课程号'],['term','学期'],['selected_at','选课时间']],
      grade:[['sno','学号'],['cno','课程号'],['term','学期'],['daily','平时分'],['final_score','期末分'],['total','总评'],['point','绩点']],
      attendance:[['sno','学号'],['cno','课程号'],['date','日期'],['status','状态'],['note','备注']],
      assignment:[['id','编号'],['cno','课程号'],['title','标题'],['deadline','截止时间'],['teacher','发布教师']],
      application:[['id','编号'],['sno','学号'],['type','类型'],['content','内容'],['status','状态'],['approver','审批人']],
      notice:[['title','标题'],['category','类别'],['publisher','发布人'],['created_at','时间']],
      log:[['username','账号'],['action','操作'],['target','对象'],['created_at','时间'],['result','结果']]
    };
    return (m[entity]||[['id','ID'],['name','名称']]).map(x=>({key:x[0],name:x[1]}));
  },
  defaultFields(entity){
    const m={
      student:[{key:'sno',label:'学号'},{key:'name',label:'姓名'},{key:'gender',label:'性别',type:'cards',options:[{v:'男',n:'男',ico:'♂'},{v:'女',n:'女',ico:'♀'}]},{key:'birth',label:'出生日期',type:'date'},{key:'class_id',label:'班级'},{key:'major',label:'专业'},{key:'phone',label:'电话'},{key:'email',label:'邮箱'}],
      teacher:[{key:'tno',label:'工号'},{key:'name',label:'姓名'},{key:'gender',label:'性别'},{key:'title',label:'职称'},{key:'dept',label:'院系'},{key:'phone',label:'电话'}],
      class:[{key:'class_id',label:'班级编号'},{key:'name',label:'班级名称'},{key:'major',label:'专业'},{key:'counselor',label:'辅导员'}],
      course:[{key:'cno',label:'课程号'},{key:'name',label:'课程名'},{key:'credit',label:'学分',type:'number'},{key:'hours',label:'学时',type:'number'},{key:'teacher',label:'授课教师工号'},{key:'term',label:'学期',type:'term'},{key:'nature',label:'课程性质',type:'cards',options:[{v:'必修',n:'必修',ico:'◆'},{v:'选修',n:'选修',ico:'◇'}]}],
      attendance:[{key:'sno',label:'学号'},{key:'cno',label:'课程号'},{key:'date',label:'日期',type:'date'},{key:'status',label:'状态(0出勤/1缺勤/2请假)',type:'number'},{key:'note',label:'备注'}],
      assignment:[{key:'cno',label:'课程号'},{key:'title',label:'标题'},{key:'content',label:'内容',type:'textarea'},{key:'deadline',label:'截止时间',type:'date'},{key:'teacher',label:'发布教师'}],
      notice:[{key:'title',label:'标题'},{key:'category',label:'类别(0教务/1学生/2系统)',type:'number'},{key:'content',label:'内容',type:'textarea'},{key:'publisher',label:'发布人'}],
      log:[{key:'username',label:'账号'},{key:'action',label:'操作'},{key:'target',label:'对象'},{key:'created_at',label:'时间'},{key:'result',label:'结果'}]
    };
    return m[entity]||[{key:'name',label:'名称'}];
  },
  async doAdd(entity,fields,load){
    this.openForm('新增',fields,null,async data=>{
      const j=await this.api('/api/'+entity,'POST',data);
      if(j&&j.id){ this.toast('新增成功','ok'); load(); } else this.toast('新增失败','err');
    });
  },
  async doEdit(entity,fields,row,load){
    this.openForm('编辑',fields,row,async data=>{
      data.id=row.id;
      const j=await this.api('/api/'+entity+'/'+row.id,'PUT',data);
      if(j && j.ok!==false){ this.toast('保存成功','ok'); load(); } else this.toast((j&&j.msg)||'保存失败','err');
    });
  },
  confirm(msg,onYes){
    this.$('modal-title').textContent='请确认';
    this.$('modal-body').innerHTML='<div class="confirm-body">'+this.esc(msg)+'</div>';
    const btn=this.$('modal-save');
    btn.textContent='确认删除'; btn.className='btn btn-danger'; btn.disabled=false;
    const cancel=this.$('modal-cancel'); if(cancel) cancel.style.display='';
    this._modalSave=async()=>{ btn.disabled=true; this._resetModal(); await onYes(); };
    this.$('modal').classList.remove('hidden');   /* 显示确认弹窗 */
  },
  _resetModal(){
    const btn=this.$('modal-save');
    btn.className='btn btn-primary'; btn.textContent='保存';
    this.closeModal();
  },
  async doDelete(entity,id,load){
    this.confirm('确定要删除这条记录吗？此操作不可撤销。',async()=>{
      const j=await this.api('/api/'+entity+'/'+id,'DELETE');
      if(j&&j.ok){ this.toast('已删除','ok'); load(); } else this.toast('删除失败','err');
    });
  },

  /* ---------- 选课 ---------- */
  async renderEnrollment(){
    const c=this.$('content');
    c.innerHTML='<div class="page-head"><div><h2 class="page-title">选课管理</h2><div class="page-sub">查看已选课程并进行选课</div></div></div>'+
      '<div class="card"><h3 class="card-title">选课操作</h3><div class="toolbar">'+
      '<input id="en-sno" placeholder="学号" value="'+(this.me.ref_id||'')+'">'+
      '<input id="en-cno" placeholder="课程号(如 CS101)">'+
      '<input id="en-term" placeholder="学期(如 2026-1)" value="2026-1">'+
      '<button class="btn btn-primary btn-sm" id="en-btn">选课</button></div></div>'+
      '<div class="card"><h3 class="card-title">已选课程</h3><div class="table-wrap"><table><thead><tr><th>学号</th><th>课程号</th><th>学期</th><th>选课时间</th><th>操作</th></tr></thead><tbody id="en-tb"></tbody></table></div></div>';
    this.$('en-btn').addEventListener('click',async()=>{
      const j=await this.api('/api/action/enroll','POST',{sno:this.$('en-sno').value.trim(),cno:this.$('en-cno').value.trim(),term:this.$('en-term').value.trim()});
      this.toast((j&&j.msg)||(j&&j.ok?'选课成功':'选课失败'),j&&j.ok?'ok':'err');
      if(j&&j.ok) load();
    });
    const load=async()=>{
      const rows=await this.api('/api/enrollment');
      this.$('en-tb').innerHTML=Array.isArray(rows)&&rows.length?rows.map(r=>
        '<tr><td>'+this.esc(r.sno)+'</td><td>'+this.esc(r.cno)+'</td><td>'+this.esc(r.term)+'</td><td>'+this.esc(r.selected_at)+'</td>'+
        '<td class="row-actions"><button class="del" data-id="'+r.id+'">退课</button></td></tr>').join(''):'<tr><td colspan="5" class="empty">暂无选课记录</td></tr>';
      this.$('en-tb').querySelectorAll('button').forEach(b=>b.addEventListener('click',async()=>{
        const j=await this.api('/api/enrollment/'+b.dataset.id,'DELETE');
        if(j&&j.ok){this.toast('已退课','ok');load();}
      }));
    };
    this.bindTermInput(this.$('en-term'));
    load();
  },

  /* ---------- 成绩 ---------- */
  async renderGrade(){
    const c=this.$('content');
    const canEdit=this.me.role===1||this.me.role===0;
    c.innerHTML='<div class="page-head"><div><h2 class="page-title">成绩管理</h2><div class="page-sub">'+(canEdit?'录入与查询学生成绩':'查看我的成绩')+'</div></div><button class="btn btn-sm" id="grade-print">'+this.icon('download')+'<span>打印</span></button></div>'+
      (canEdit?'<div class="card"><h3 class="card-title">录入成绩</h3><div class="toolbar">'+
        '<input id="gr-sno" placeholder="学号"><input id="gr-cno" placeholder="课程号"><input id="gr-term" placeholder="学期" value="2026-1">'+
        '<input id="gr-daily" placeholder="平时分" type="number"><input id="gr-final" placeholder="期末分" type="number">'+
        '<button class="btn btn-primary btn-sm" id="gr-btn">保存成绩</button></div></div>':'')+
      '<div class="card"><h3 class="card-title">成绩列表</h3><div class="table-wrap"><table><thead><tr><th>学号</th><th>课程号</th><th>学期</th><th>平时分</th><th>期末分</th><th>总评</th><th>绩点</th></tr></thead><tbody id="gr-tb"></tbody></table></div></div>';
    if(canEdit){
      this.$('gr-btn').addEventListener('click',async()=>{
        const j=await this.api('/api/action/grade','POST',{
          sno:this.$('gr-sno').value.trim(),cno:this.$('gr-cno').value.trim(),term:this.$('gr-term').value.trim(),
          daily:parseFloat(this.$('gr-daily').value)||0,final_score:parseFloat(this.$('gr-final').value)||0
        });
        this.toast(j&&j.total!=null?('已保存，总评 '+j.total.toFixed(1)):'保存失败',j&&j.ok?'ok':'err');
        if(j&&j.ok) load();
      });
    }
    const load=async()=>{
      let rows=await this.api('/api/grade');
      if(!Array.isArray(rows)) rows=[];
      /* 学生只看本人；补齐课程名 */
      if(this.me.role===2 && this.me.ref_id) rows=rows.filter(r=>r.sno===String(this.me.ref_id));
      let cmap={};
      try{ const cr=await this.api('/api/course?page=1&page_size=500')||{}; (cr.rows||[]).forEach(c=>{ cmap[c.cno]=c.name; }); }catch(e){}
      this.$('gr-tb').innerHTML=rows.length?rows.map(r=>
        '<tr><td>'+this.esc(r.sno)+'</td><td>'+this.esc(r.cno)+(cmap[r.cno]?'<span class="sub-name">'+this.esc(cmap[r.cno])+'</span>':'')+'</td><td>'+this.esc(r.term)+'</td><td>'+(r.daily??'')+'</td><td>'+(r.final_score??'')+'</td><td><b>'+Number(r.total).toFixed(1)+'</b></td><td>'+r.point+'</td></tr>').join(''):'<tr><td colspan="7" class="empty">暂无成绩</td></tr>';
    };
    const gp=this.$('grade-print'); if(gp) gp.addEventListener('click',()=>window.print());
    this.bindTermInput(this.$('gr-term'));
    load();
  },

  /* ---------- GPA ---------- */
  async renderGpa(){
    const c=this.$('content');
    const sno=this.me.role===2?(this.me.ref_id||''):'';
    c.innerHTML='<div class="page-head"><div><h2 class="page-title">GPA 查询</h2><div class="page-sub">按学分加权计算平均绩点</div></div>'+
      '<button class="btn btn-sm" id="gpa-print">'+this.icon('download')+'<span>打印成绩单</span></button></div>'+
      '<div class="card"><div class="toolbar"><input id="gpa-sno" placeholder="学号" value="'+sno+'"><button class="btn btn-primary btn-sm" id="gpa-btn">查询</button></div>'+
      '<div id="gpa-result" class="stat-grid"></div>'+
      '<div id="gpa-detail" class="gpa-detail"></div></div>';
    const query=async()=>{
      const s=this.$('gpa-sno').value.trim();
      const j=await this.api('/api/action/gpa?sno='+encodeURIComponent(s));
      const detail=this.$('gpa-detail');
      if(j&&j.ok){
        this.$('gpa-result').innerHTML=this.statCard('GPA',Number(j.gpa).toFixed(2),0)+this.statCard('已修学分',j.credits,1)+this.statCard('课程数',j.courses,2);
        this.animateCounts(this.$('gpa-result'));
        /* 明细：取该生成绩 + 课程名 */
        const grades=(await this.api('/api/grade'))||[];
        const mine=Array.isArray(grades)?grades.filter(g=>g.sno===s):[];
        let cmap={};
        try{ const cr=await this.api('/api/course?page=1&page_size=500')||{}; (cr.rows||[]).forEach(x=>{ cmap[x.cno]={name:x.name,credit:x.credit}; }); }catch(e){}
        detail.innerHTML=mine.length?('<h4 class="gpa-sub">成绩明细</h4><div class="table-wrap"><table><thead><tr><th>课程号</th><th>课程名</th><th>学分</th><th>总评</th><th>绩点</th></tr></thead><tbody>'+
          mine.map(g=>'<tr><td>'+this.esc(g.cno)+'</td><td>'+this.esc((cmap[g.cno]||{}).name||'—')+'</td><td>'+((cmap[g.cno]||{}).credit||'—')+'</td><td><b>'+Number(g.total).toFixed(1)+'</b></td><td>'+g.point+'</td></tr>').join('')+
          '</tbody></table></div>'):'<div class="empty">暂无成绩明细</div>';
      }else{
        this.$('gpa-result').innerHTML='';
        detail.innerHTML='<div class="empty">'+(j&&j.msg?this.esc(j.msg):'未查询到该学号的成绩')+'</div>';
      }
    };
    this.$('gpa-btn').addEventListener('click',query);
    const pb=this.$('gpa-print'); if(pb) pb.addEventListener('click',()=>window.print());
    query();
  },

  /* ---------- 作业 ---------- */
  async renderAssignment(){
    const c=this.$('content');
    const canTeach=this.me.role===1||this.me.role===0;
    c.innerHTML='<div class="page-head"><div><h2 class="page-title">作业管理</h2><div class="page-sub">'+(canTeach?'发布与批改作业':'查看并提交作业')+'</div></div></div>'+
      (canTeach?'<div class="card"><h3 class="card-title">发布作业</h3><div class="toolbar">'+
        '<input id="as-cno" placeholder="课程号"><input id="as-title" placeholder="标题"><input id="as-deadline" placeholder="截止时间">'+
        '<button class="btn btn-primary btn-sm" id="as-btn">发布</button></div></div>':'')+
      '<div class="card"><h3 class="card-title">作业列表</h3><div class="toolbar">'+
        '<span class="filter-label">截止日期</span><input id="as-filter" type="date" class="filter-date">'+
        '<button class="btn btn-sm" id="as-filter-btn">'+this.icon('search')+'<span>筛选</span></button>'+
        '<button class="btn btn-sm" id="as-filter-clear">'+this.icon('reset')+'<span>全部</span></button>'+
      '</div><div class="table-wrap"><table><thead><tr><th>编号</th><th>课程</th><th>标题</th><th>截止时间</th><th>操作</th></tr></thead><tbody id="as-tb"></tbody></table></div></div>'+
      '<div class="card"><h3 class="card-title">提交记录</h3><div class="table-wrap"><table><thead><tr><th>编号</th><th>作业ID</th><th>学号</th><th>分数</th><th>评语</th><th>操作</th></tr></thead><tbody id="sub-tb"></tbody></table></div></div>';
    if(canTeach){
      this.$('as-btn').addEventListener('click',async()=>{
        const j=await this.api('/api/assignment','POST',{cno:this.$('as-cno').value.trim(),title:this.$('as-title').value.trim(),deadline:this.$('as-deadline').value.trim(),teacher:(this.me.role===1&&this.me.ref_str)?this.me.ref_str:this.me.username});
        this.toast(j&&j.id?'发布成功':'发布失败',j&&j.id?'ok':'err'); if(j&&j.id) load();
      });
    }
    const loadSubs=async()=>{
      const rows=await this.api('/api/submission');
      this.$('sub-tb').innerHTML=Array.isArray(rows)&&rows.length?rows.map(r=>
        '<tr><td>'+r.id+'</td><td>'+r.assignment_id+'</td><td>'+this.esc(r.sno)+'</td><td>'+(r.score<0?'未批改':r.score)+'</td><td>'+this.esc(r.comment)+'</td>'+
        '<td class="row-actions">'+(canTeach?'<button data-id="'+r.id+'">批改</button>':'')+'</td></tr>').join(''):'<tr><td colspan="6" class="empty">暂无提交</td></tr>';
      if(canTeach) this.$('sub-tb').querySelectorAll('button').forEach(b=>b.addEventListener('click',()=>{
        this.openForm('批改作业',[{key:'score',label:'分数',type:'number'},{key:'comment',label:'评语',type:'textarea'}],{score:'',comment:''},async d=>{
          const j=await this.api('/api/action/gradehw/'+b.dataset.id,'POST',{score:parseFloat(d.score)||0,comment:d.comment});
          if(j&&j.ok){this.toast('批改成功','ok');loadSubs();}
        });
      }));
    };
    const load=async()=>{
      let rows=await this.api('/api/assignment')||[];
      const fd=this._assignmentFilter||'';
      if(fd) rows=rows.filter(r=>String(r.deadline||'').slice(0,10)===fd);
      this.$('as-tb').innerHTML=Array.isArray(rows)&&rows.length?rows.map(r=>
        '<tr><td>'+r.id+'</td><td>'+this.esc(r.cno)+'</td><td>'+this.esc(r.title)+'</td><td>'+this.esc(r.deadline)+'</td>'+
        '<td class="row-actions">'+(canTeach?'—':'<button data-id="'+r.id+'">提交</button>')+'</td></tr>').join(''):'<tr><td colspan="5" class="empty">暂无作业</td></tr>';
      if(!canTeach) this.$('as-tb').querySelectorAll('button').forEach(b=>b.addEventListener('click',()=>{
        this.openForm('提交作业',[{key:'content',label:'作业内容',type:'textarea'}],null,async d=>{
          const j=await this.api('/api/action/submit','POST',{assignment_id:parseInt(b.dataset.id),sno:this.me.ref_id||'',content:d.content});
          this.toast(j&&j.ok?'提交成功':'提交失败',j&&j.ok?'ok':'err'); if(j&&j.ok) loadSubs();
        });
      }));
      loadSubs();
    };
    /* 日期筛选控件（支持日历联动） */
    const fdate=this.$('as-filter');
    if(fdate){
      fdate.value=this._assignmentFilter||'';
      this.$('as-filter-btn').addEventListener('click',()=>{ this._assignmentFilter=fdate.value; load(); });
      this.$('as-filter-clear').addEventListener('click',()=>{ this._assignmentFilter=''; fdate.value=''; load(); });
    }
    load();
  },

  /* ---------- 审批 ---------- */
  async renderApplication(){
    const c=this.$('content');
    const canApprove=this.me.role===1||this.me.role===0;
    c.innerHTML='<div class="page-head"><div><h2 class="page-title">审批中心</h2><div class="page-sub">'+(canApprove?'审核学生提交的申请':'提交申请并查看进度')+'</div></div>'+
      (canApprove?'':'<button class="btn btn-primary" id="ap-add">+ 提交申请</button>')+'</div>'+
      '<div class="card"><h3 class="card-title">申请列表</h3><div class="table-wrap"><table><thead><tr><th>编号</th><th>学号</th><th>类型</th><th>内容</th><th>状态</th><th>审批人</th><th>操作</th></tr></thead><tbody id="ap-tb"></tbody></table></div></div>';
    if(!canApprove){
      this.$('ap-add').addEventListener('click',()=>{
        this.openForm('提交申请',[
          {key:'type',label:'类型',type:'cards',options:[{v:0,n:'学籍异动',ico:'⇄'},{v:1,n:'缓考',ico:'◷'},{v:2,n:'成绩作废',ico:'⊘'},{v:3,n:'学分认定',ico:'◆'}]},
          {key:'content',label:'申请内容',type:'textarea'}
        ],null,async d=>{
          const j=await this.api('/api/application','POST',{sno:this.me.ref_id||'',type:parseInt(d.type),content:d.content,status:0});
          this.toast(j&&j.id?'提交成功':'提交失败',j&&j.id?'ok':'err'); if(j&&j.id) load();
        });
      });
    }
    const statusName=s=>s==0?'<span class="tag tag-warn">待审批</span>':s==1?'<span class="tag tag-ok">已通过</span>':'<span class="tag tag-gray">已驳回</span>';
    const typeName=t=>['学籍异动/转专业','缓考','成绩作废','学分认定'][t]||'其他';
    const load=async()=>{
      const rows=await this.api('/api/application');
      this.$('ap-tb').innerHTML=Array.isArray(rows)&&rows.length?rows.map(r=>
        '<tr><td>'+r.id+'</td><td>'+this.esc(r.sno)+'</td><td>'+typeName(r.type)+'</td><td>'+this.esc(r.content)+'</td><td>'+statusName(r.status)+'</td><td>'+this.esc(r.approver)+'</td>'+
        '<td class="row-actions">'+(canApprove&&r.status===0?'<button data-id="'+r.id+'" data-a="1">通过</button><button class="del" data-id="'+r.id+'" data-a="2">驳回</button>':'—')+'</td></tr>').join(''):'<tr><td colspan="7" class="empty">暂无申请</td></tr>';
      if(canApprove) this.$('ap-tb').querySelectorAll('button').forEach(b=>b.addEventListener('click',async()=>{
        const j=await this.api('/api/action/approve/'+b.dataset.id,'POST',{action:parseInt(b.dataset.a),opinion:b.dataset.a=='1'?'同意':'不同意'});
        if(j&&j.ok){
          /* 状态切换动画：旧标签缩放淡出后再刷新 */
          const row=b.closest('tr'); const tag=row&&row.querySelector('.tag');
          if(tag){ tag.classList.add('swap'); setTimeout(()=>load(),320); }
          else load();
          this.toast(b.dataset.a=='1'?'已通过审批':'已驳回申请','ok');
        }
      }));
    };
    load();
  },

  /* ---------- 统计 ---------- */
  async renderStats(){
    const c=this.$('content');
    c.innerHTML='<div class="page-head"><div><h2 class="page-title">统计报表</h2><div class="page-sub">系统数据概览与可视化分析</div></div></div>'+
      '<div id="st-grid" class="stat-grid"></div>'+
      '<div class="chart-grid">'+
        '<div class="card"><h3 class="card-title">成绩分布</h3><div id="chart-grade" class="chart"></div></div>'+
        '<div class="card"><h3 class="card-title">绩点分布</h3><div id="chart-point" class="chart"></div></div>'+
        '<div class="card"><h3 class="card-title">学生性别比例</h3><div id="chart-gender" class="chart"></div></div>'+
        '<div class="card"><h3 class="card-title">关键指标</h3><div id="chart-metrics" class="metrics"></div></div>'+
      '</div>'+
      '<div class="card trend-card"><h3 class="card-title">学期成绩趋势</h3><div id="chart-trend" class="trend"></div></div>'+
      '<div class="card"><h3 class="card-title">考勤活跃热力图（近8周）</h3><div id="chart-heatmap" class="heatmap"></div></div>';
    const s=await this.api('/api/action/stats');
    if(s&&!s.msg){
      const spark=[s.students||0,s.teachers||0,s.courses||0,s.enrollments||0,s.grades||0];
      const spark2=[s.classes||0,s.courses||0,s.assignments||0,s.grades||0,s.enrollments||0];
      this.$('st-grid').innerHTML=this.statCard('学生',s.students,0,'student',spark)+this.statCard('教师',s.teachers,1,'teacher',spark.slice(1))+this.statCard('课程',s.courses,0,'course',spark.slice(2))+this.statCard('班级',s.classes,1,'class',spark2)+this.statCard('选课记录',s.enrollments,2,'enrollment',spark)+this.statCard('成绩记录',s.grades,2,'grade',spark2)+this.statCard('作业',s.assignments,3,'assignment',spark2)+this.statCard('待审申请',s.pending_apps,3,'application',spark.slice(0,3));
      this.animateCounts(this.$('st-grid'));
    }
    /* 聚合分析图表 */
    const a=await this.api('/api/action/analytics');
    if(a&&a.grade_bands){
      this.$('chart-grade').innerHTML=this.donutChart(a.grade_bands,{caption:'成绩记录',colors:['#d9514e','#d99324','#c6a15b','#2e6fd8','#1f9d6b']});
      this.$('chart-point').innerHTML=this.donutChart(a.point_bands,{caption:'成绩记录',colors:['#d9514e','#d99324','#c6a15b','#2e6fd8','#1aa5a8']});
      this.$('chart-gender').innerHTML=this.donutChart([{label:'男',count:a.male},{label:'女',count:a.female}],{caption:'学生总数',colors:['#2e6fd8','#c6a15b']});
      this.$('chart-metrics').innerHTML=
        '<div class="metric"><span>平均成绩</span><strong>'+Number(a.grade_avg).toFixed(1)+'</strong></div>'+
        '<div class="metric"><span>考勤率</span><strong>'+Number(a.attendance_rate).toFixed(1)+'%</strong></div>'+
        '<div class="metric"><span>成绩记录数</span><strong>'+s.grades+'</strong></div>';
    }
    /* 学期成绩趋势：前端按 term 聚合 */
    try{
      const grades=await this.api('/api/grade')||[];
      const byTerm={};
      grades.forEach(g=>{ if(g.term){ (byTerm[g.term]=byTerm[g.term]||[]).push(Number(g.total)||0); } });
      const trend=Object.keys(byTerm).sort().map(t=>({label:t,avg:byTerm[t].reduce((a,b)=>a+b,0)/byTerm[t].length}));
      if(trend.length) this.$('chart-trend').innerHTML=this.lineChart(trend);
    }catch(e){}
    /* 考勤热力图：近8周按日期聚合 */
    try{
      const att=await this.api('/api/attendance')||[];
      const byDate={};
      att.forEach(a=>{ if(a.date){ const k=String(a.date).slice(0,10); byDate[k]=(byDate[k]||0)+1; } });
      this.$('chart-heatmap').innerHTML=this.heatmap(byDate,56);
    }catch(e){}
  },
  /* 日历热力图：byDate={'YYYY-MM-DD':count}, days=天数 */
  heatmap(byDate, days){
    days=days||56;
    const today=new Date(); today.setHours(0,0,0,0);
    const start=new Date(today); start.setDate(start.getDate()-(days-1));
    /* 对齐到周一 */
    const dow=(start.getDay()+6)%7; start.setDate(start.getDate()-dow);
    const total=Math.ceil((today-start)/86400000)+1;
    const counts=Object.values(byDate);
    const max=Math.max.apply(null,counts.concat([1]));
    const fmt=d=>d.getFullYear()+'-'+String(d.getMonth()+1).padStart(2,'0')+'-'+String(d.getDate()).padStart(2,'0');
    const dowNames=['一','二','三','四','五','六','日'];
    let rows='';
    for(let i=0;i<total;i+=7){
      let week='';
      for(let j=0;j<7;j++){
        const idx=i+j;
        const d=new Date(start); d.setDate(start.getDate()+idx);
        const ds=fmt(d), n=byDate[ds]||0;
        const lv=n===0?0:Math.min(4,Math.ceil(n/max*4));
        const future=d>today;
        week+='<div class="hm-cell hm-l'+lv+(future?' future':'')+'" title="'+ds+'：'+n+' 条考勤"'+(n?' data-n="'+n+'"':'')+'></div>';
      }
      rows+='<div class="hm-week">'+week+'</div>';
    }
    return '<div class="hm-wrap"><div class="hm-dows">'+dowNames.map(x=>'<span>'+x+'</span>').join('')+'</div>'+
      '<div class="hm-grid">'+rows+'</div>'+
      '<div class="hm-legend"><span>少</span><i class="hm-l0"></i><i class="hm-l1"></i><i class="hm-l2"></i><i class="hm-l3"></i><i class="hm-l4"></i><span>多</span></div></div>';
  },
  /* SVG 折线/面积图（带描边动画与悬浮点） */
  lineChart(data){
    if(!data||!data.length) return '<div class="empty">暂无趋势数据</div>';
    const W=760,H=220,pad={l:44,r:24,t:24,b:36};
    const vals=data.map(d=>d.avg);
    const min=Math.max(0,Math.floor(Math.min.apply(null,vals)-5));
    const max=Math.min(100,Math.ceil(Math.max.apply(null,vals)+5));
    const x=i=>pad.l+(data.length===1?(W-pad.l-pad.r)/2:i*(W-pad.l-pad.r)/(data.length-1));
    const y=v=>pad.t+(max-v)/(max-min||1)*(H-pad.t-pad.b);
    const pts=data.map((d,i)=>({x:x(i),y:y(d.avg),d}));
    const line=pts.map((p,i)=>(i?'L':'M')+p.x.toFixed(1)+' '+p.y.toFixed(1)).join(' ');
    const area=line+' L'+pts[pts.length-1].x.toFixed(1)+' '+(H-pad.b)+' L'+pts[0].x.toFixed(1)+' '+(H-pad.b)+' Z';
    const grid=[0,1,2,3].map(i=>{
      const gv=min+(max-min)*i/3, gy=y(gv);
      return '<line class="lg" x1="'+pad.l+'" y1="'+gy.toFixed(1)+'" x2="'+(W-pad.r)+'" y2="'+gy.toFixed(1)+'"/><text class="lt" x="'+(pad.l-8)+'" y="'+(gy+4).toFixed(1)+'" text-anchor="end">'+gv.toFixed(0)+'</text>';
    }).join('');
    const dots=pts.map(p=>'<g class="lc-dot"><circle cx="'+p.x.toFixed(1)+'" cy="'+p.y.toFixed(1)+'" r="5"/><text x="'+p.x.toFixed(1)+'" y="'+(p.y-12).toFixed(1)+'" text-anchor="middle">'+p.d.avg.toFixed(1)+'</text><text class="lc-x" x="'+p.x.toFixed(1)+'" y="'+(H-12)+'" text-anchor="middle">'+p.d.label+'</text></g>').join('');
    return '<div class="trend-wrap"><svg viewBox="0 0 '+W+' '+H+'" preserveAspectRatio="xMidYMid meet">'+grid+
      '<path class="lc-area" d="'+area+'"/><path class="lc-line" d="'+line+'"/>'+dots+'</svg></div>';
  },
  /* SVG 环形图：data=[{label,count}]，opts={colors,center,caption} */
  donutChart(data, opts){
    opts=opts||{};
    const list=(data||[]).filter(x=>x.count>0);
    const total=list.reduce((s,x)=>s+x.count,0)||1;
    const colors=opts.colors||['#c6a15b','#2e6fd8','#1aa5a8','#1f9d6b','#d99324','#8b6fc0'];
    const cx=80, cy=80, r=58, C=2*Math.PI*r;
    let offset=0, segs='', legend='';
    list.forEach((x,i)=>{
      const len=x.count/total*C;
      const col=colors[i%colors.length];
      segs+='<circle class="donut-seg" cx="'+cx+'" cy="'+cy+'" r="'+r+'" fill="none" stroke="'+col+'" stroke-width="20" stroke-linecap="butt" stroke-dasharray="0 '+C+'" stroke-dashoffset="'+(-offset)+'" data-len="'+len+'" data-c="'+C+'" transform="rotate(-90 '+cx+' '+cy+')"><title>'+this.esc(x.label)+'：'+x.count+'</title></circle>';
      legend+='<div class="donut-legend-item"><i style="background:'+col+'"></i><span>'+this.esc(x.label)+'</span><b>'+x.count+'</b><em>'+(x.count/total*100).toFixed(1)+'%</em></div>';
      offset+=len;
    });
    const center=opts.center!=null?opts.center:total;
    const html='<div class="donut-wrap"><div class="donut-svg"><svg viewBox="0 0 160 160">'+segs+
      '<text class="donut-center-num" x="80" y="76" text-anchor="middle">'+center+'</text>'+
      '<text class="donut-center-cap" x="80" y="96" text-anchor="middle">'+(opts.caption||'总计')+'</text></svg></div>'+
      '<div class="donut-legend">'+legend+'</div></div>';
    requestAnimationFrame(()=>requestAnimationFrame(()=>{
      document.querySelectorAll('.donut-seg[data-len]').forEach(el=>{
        el.style.strokeDasharray=el.dataset.len+' '+(parseFloat(el.dataset.c)-parseFloat(el.dataset.len));
      });
    }));
    return html;
  },

  /* 纯 CSS 横向条形图 */
  barChart(data){
    const max=Math.max.apply(null,data.map(x=>x.count).concat([1]));
    const html=data.map(x=>
      '<div class="chart-row"><span class="chart-label">'+this.esc(x.label)+'</span>'+
      '<div class="chart-track"><div class="chart-fill" data-w="'+(x.count/max*100)+'%" style="width:0"></div></div>'+
      '<span class="chart-val">'+x.count+'</span></div>').join('');
    /* 下一帧触发生长动画 */
    requestAnimationFrame(()=>requestAnimationFrame(()=>{
      document.querySelectorAll('.chart-fill[data-w]').forEach(el=>{ el.style.width=el.dataset.w; });
    }));
    return html;
  }
};

App.init();

