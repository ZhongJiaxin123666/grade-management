# -*- coding: utf-8 -*-
"""把 C 后端版前端改造成纯 localStorage 在线版：只替换 api() 数据层，UI 代码全部复用。"""
import os, re

BASE = r"C:\Users\ycz\WorkBuddy\2026-12-11-13-50-57\c_sms"
src = os.path.join(BASE, "www", "index.html")
dst = os.path.join(BASE, "online", "index.html")

html = open(src, encoding="utf-8").read()

# 新的数据层：用 localStorage 模拟后端全部接口，返回与原 api() 一致的 Promise<json>
NEW_API = r"""/* ---------- 数据层：浏览器本地存储版（每人数据互相隔离） ---------- */
/* 数据全部存在当前浏览器的 localStorage，换浏览器/设备即另一份独立数据 */
var DB_KEY = 'wb_sms_online_db';
var LS_TOKEN = 'wb_sms_online_token';

function dbLoad(){
  try{
    var raw = localStorage.getItem(DB_KEY);
    if(raw){ var d = JSON.parse(raw); if(d && d.students && d.scores && d.users) return d; }
  }catch(e){}
  /* 首次使用：预置示例数据 */
  var seed = {
    nextStu: 6, nextScore: 13,
    users: [
      {username:'admin', password:'123456', role:'管理员'},
      {username:'teacher', password:'123456', role:'教师'}
    ],
    students: [
      {id:1,name:'张三',student_no:'20240001',gender:'男',class_name:'计算机2401班',phone:'13800138001'},
      {id:2,name:'李娜',student_no:'20240002',gender:'女',class_name:'计算机2401班',phone:'13800138002'},
      {id:3,name:'王强',student_no:'20240003',gender:'男',class_name:'软件工程2402班',phone:'13800138003'},
      {id:4,name:'刘洋',student_no:'20240004',gender:'女',class_name:'软件工程2402班',phone:'13800138004'},
      {id:5,name:'陈静',student_no:'20240005',gender:'女',class_name:'人工智能2401班',phone:'13800138005'}
    ],
    scores: [
      {id:1,student_id:1,subject:'高等数学',score:92,term:'2024-1',exam_date:'2025-01-10'},
      {id:2,student_id:1,subject:'大学英语',score:85,term:'2024-1',exam_date:'2025-01-10'},
      {id:3,student_id:1,subject:'C语言程序设计',score:96,term:'2024-1',exam_date:'2025-01-12'},
      {id:4,student_id:2,subject:'高等数学',score:78,term:'2024-1',exam_date:'2025-01-10'},
      {id:5,student_id:2,subject:'大学英语',score:91,term:'2024-1',exam_date:'2025-01-10'},
      {id:6,student_id:2,subject:'C语言程序设计',score:83,term:'2024-1',exam_date:'2025-01-12'},
      {id:7,student_id:3,subject:'高等数学',score:56,term:'2024-1',exam_date:'2025-01-10'},
      {id:8,student_id:3,subject:'大学英语',score:72,term:'2024-1',exam_date:'2025-01-10'},
      {id:9,student_id:3,subject:'C语言程序设计',score:68,term:'2024-1',exam_date:'2025-01-12'},
      {id:10,student_id:4,subject:'高等数学',score:88,term:'2024-1',exam_date:'2025-01-10'},
      {id:11,student_id:4,subject:'大学英语',score:95,term:'2024-1',exam_date:'2025-01-10'},
      {id:12,student_id:5,subject:'高等数学',score:81,term:'2024-1',exam_date:'2025-01-10'}
    ]
  };
  try{ localStorage.setItem(DB_KEY, JSON.stringify(seed)); }catch(e){}
  return seed;
}
function dbSave(d){ try{ localStorage.setItem(DB_KEY, JSON.stringify(d)); }catch(e){} }
function qsGet(query, key){
  if(!query) return '';
  var parts = query.split('?'); query = parts[parts.length-1];
  var arr = query.split('&');
  for(var i=0;i<arr.length;i++){
    var kv = arr[i].split('=');
    if(kv[0] === key) return decodeURIComponent((kv[1]||'').replace(/\+/g,' '));
  }
  return '';
}
function stuName(db, id){
  for(var i=0;i<db.students.length;i++) if(db.students[i].id === id) return db.students[i].name;
  return '未知学生';
}
function scoreFull(db, sc){
  return {id:sc.id, student_id:sc.student_id, student_name:stuName(db,sc.student_id),
          subject:sc.subject, score:sc.score, term:sc.term, exam_date:sc.exam_date};
}

/* 本地 AI 助手（与 C 版同款规则引擎） */
function localAI(db, q){
  q = q || '';
  var low = q.toLowerCase();
  function has(keys){ for(var i=0;i<keys.length;i++) if(q.indexOf(keys[i])>=0 || low.indexOf(keys[i])>=0) return true; return false; }
  function line(a,b){ return a + ': ' + b + '\n'; }
  if(has(['你好','您好','嗨','hi','hello','帮助','功能','你是谁'])){
    return '你好！我是成绩助手，可以帮你：\n• 查询学生成绩（如「张三的成绩」）\n• 查找不及格科目（如「谁不及格」）\n• 查看班级排名与平均分\n• 查询某科目整体情况\n• 统计学生数量、及格率\n直接输入问题即可。';
  }
  if(has(['不及格','挂科','没及格'])){
    var fails = db.scores.filter(function(s){return s.score<60;});
    if(!fails.length) return '好消息！目前没有不及格的科目，大家都过关了。';
    var t = '目前共有 ' + fails.length + ' 人次不及格：\n';
    fails.slice(0,15).forEach(function(s){ t += '• ' + stuName(db,s.student_id) + ' 的' + s.subject + ' ' + s.score + ' 分\n'; });
    return t;
  }
  if(has(['排名','最好','第一','最高','优秀','厉害','名次'])){
    var byStu = {};
    db.students.forEach(function(st){
      var arr = db.scores.filter(function(s){return s.student_id===st.id;});
      if(arr.length) byStu[st.id] = arr.reduce(function(a,b){return a+b.score;},0)/arr.length;
    });
    var rank = db.students.filter(function(st){return byStu[st.id]!=null;})
      .sort(function(a,b){return byStu[b.id]-byStu[a.id];});
    if(!rank.length) return '目前还没有成绩数据，无法排名。';
    var t = '按平均分排名（共 ' + rank.length + ' 人）：\n';
    rank.slice(0,8).forEach(function(st,i){ t += (i+1) + '. ' + st.name + ' — 平均 ' + byStu[st.id].toFixed(2) + ' 分\n'; });
    return t;
  }
  if(has(['及格率','优秀率','统计','整体','平均成绩','总体','全班','多少人','几个学生'])){
    if(!db.scores.length) return '目前还没有成绩数据。';
    var sum=0, pass=0, exc=0;
    db.scores.forEach(function(s){ sum+=s.score; if(s.score>=60)pass++; if(s.score>=90)exc++; });
    var subs={}; db.scores.forEach(function(s){subs[s.subject]=1;});
    return '系统概况：\n• 学生 ' + db.students.length + ' 人，成绩记录 ' + db.scores.length + ' 条\n' +
      '• 总平均分 ' + (sum/db.scores.length).toFixed(2) + '\n' +
      '• 及格率 ' + (pass*100/db.scores.length).toFixed(1) + '%\n' +
      '• 优秀率 ' + (exc*100/db.scores.length).toFixed(1) + '%\n' +
      '• 共开设 ' + Object.keys(subs).length + ' 个科目';
  }
  /* 科目查询 */
  var subNames = {}; db.scores.forEach(function(s){subNames[s.subject]=1;});
  for(var sub in subNames){ if(q.indexOf(sub)>=0){
    var arr = db.scores.filter(function(s){return s.subject===sub;});
    var mx=Math.max.apply(null,arr.map(function(s){return s.score;}));
    var mn=Math.min.apply(null,arr.map(function(s){return s.score;}));
    var av=arr.reduce(function(a,b){return a+b.score;},0)/arr.length;
    return '「'+sub+'」整体情况：\n• 参考人数 '+arr.length+' 人\n• 平均 '+av.toFixed(2)+' 分\n• 最高 '+mx+' 分，最低 '+mn+' 分\n';
  }}
  /* 学生查询 */
  for(var i=0;i<db.students.length;i++){ var st=db.students[i]; if(q.indexOf(st.name)>=0){
    var arr = db.scores.filter(function(s){return s.student_id===st.id;});
    if(!arr.length) return st.name + ' 目前还没有成绩记录。';
    var av=arr.reduce(function(a,b){return a+b.score;},0)/arr.length;
    var mx=Math.max.apply(null,arr.map(function(s){return s.score;}));
    var mn=Math.min.apply(null,arr.map(function(s){return s.score;}));
    var t = st.name + ' 的成绩：共 ' + arr.length + ' 科，平均 ' + av.toFixed(2) + ' 分，最高 ' + mx + '，最低 ' + mn + '\n';
    arr.forEach(function(s){ t += '• ' + s.subject + '：' + s.score + ' 分\n'; });
    return t;
  }}
  return '我不太确定你的问题。你可以问我：\n• 「谁不及格？」\n• 「张三的成绩怎么样？」\n• 「班级排名」\n• 「高等数学考得怎么样？」\n• 「全班及格率是多少？」\n输入「帮助」查看全部功能。';
}

/* 个人成绩分析（含学习建议） */
function localAnalysis(db, id){
  var st = null;
  for(var i=0;i<db.students.length;i++) if(db.students[i].id===id){ st=db.students[i]; break; }
  if(!st) return {ok:false, msg:'未找到该学生'};
  var mine = db.scores.filter(function(s){return s.student_id===id;});
  var cnt=mine.length, sum=0, mx=-1, mn=101, pass=0, exc=0;
  mine.forEach(function(s){ sum+=s.score; if(s.score>mx)mx=s.score; if(s.score<mn)mn=s.score; if(s.score>=60)pass++; if(s.score>=90)exc++; });
  var avg = cnt?sum/cnt:0, passRate = cnt?pass*100/cnt:0;
  if(!cnt){ mx=0; mn=0; }
  /* 排名 */
  var byStu = {};
  db.students.forEach(function(s){
    var arr = db.scores.filter(function(x){return x.student_id===s.id;});
    if(arr.length) byStu[s.id] = arr.reduce(function(a,b){return a+b.score;},0)/arr.length;
  });
  var ids = Object.keys(byStu).map(Number).sort(function(a,b){return byStu[b]-byStu[a];});
  var rank = ids.indexOf(id)+1, ranked = ids.length;
  /* 各科 */
  var subjMap = {};
  mine.forEach(function(s){ subjMap[s.subject] = s.score; });
  var subjects = Object.keys(subjMap).map(function(name){
    var arr = db.scores.filter(function(s){return s.subject===name;});
    var cavg = arr.reduce(function(a,b){return a+b.score;},0)/arr.length;
    return {name:name, score:subjMap[name], class_avg:cavg, diff:subjMap[name]-cavg};
  });
  /* 学习建议 */
  var advice = [];
  function add(type,text){ advice.push({type:type,text:text}); }
  if(!cnt){ add('info','该学生暂无成绩记录，建议先录入成绩后再生成学习建议。'); }
  else{
    if(avg>=90 && rank===1) add('good','整体表现非常突出，平均分 '+avg.toFixed(2)+'，班级第 1 名。建议保持优势，挑战更高难度内容。');
    else if(avg>=90) add('good','整体表现优秀，平均分 '+avg.toFixed(2)+'，班级第 '+rank+'/'+ranked+' 名。知识掌握扎实，保持当前节奏即可。');
    else if(avg>=75) add('good','整体表现良好，平均分 '+avg.toFixed(2)+'，班级第 '+rank+'/'+ranked+' 名。基础较稳，仍有上升空间。');
    else if(avg>=60) add('warn','整体达到及格水平，平均分 '+avg.toFixed(2)+'，班级第 '+rank+'/'+ranked+' 名。建议查漏补缺，争取向良好档迈进。');
    else add('danger','平均分 '+avg.toFixed(2)+'，低于及格线，班级第 '+rank+'/'+ranked+' 名。需尽快梳理薄弱知识点，制定补强计划。');
    var worst=null; subjects.forEach(function(s){ if(!worst||s.diff<worst.diff) worst=s; });
    if(worst && worst.diff < -3) add('danger','「'+worst.name+'」是当前最薄弱科目：'+worst.score+' 分，低于班级平均 '+Math.abs(worst.diff).toFixed(1)+' 分。建议优先安排该科复习，从错题和基础概念入手。');
    var fc = subjects.filter(function(s){return s.score<60;}).length;
    if(fc>0) add('danger','有 '+fc+' 个科目不及格，需重点关注并及时补考。建议先看懂课本例题，再针对性刷题巩固。');
    var best=null; subjects.forEach(function(s){ if(!best||s.diff>best.diff) best=s; });
    if(best && best.diff>3) add('good','「'+best.name+'」是优势科目：'+best.score+' 分，高于班级平均 '+best.diff.toFixed(1)+' 分。可保持学习方法。');
    if(subjects.length>=2){
      var hi=Math.max.apply(null,subjects.map(function(s){return s.score;}));
      var lo=Math.min.apply(null,subjects.map(function(s){return s.score;}));
      if(hi-lo>20) add('warn','各科差距达 '+(hi-lo)+' 分（最高 '+hi+' / 最低 '+lo+'），存在偏科。建议均衡分配学习时间。');
    }
    subjects.forEach(function(s){
      var tip=null;
      if(/数学|高数/.test(s.name)) tip='数学类科目重在理解概念与多练真题，建议整理错题本，每周复盘一次。';
      else if(/英语|外语/.test(s.name)) tip='英语类科目贵在坚持，建议每天背单词、读短文，积累词汇与语感。';
      else if(/c语言|程序|编程|数据结构/i.test(s.name)) tip='编程类科目需要多动手实践，建议独立完成课后习题并多写代码。';
      if(tip) add('info','针对「'+s.name+'」：'+tip);
    });
  }
  return {
    ok:true, id:st.id, name:st.name, student_no:st.student_no, class_name:st.class_name,
    count:cnt, avg:avg, max:mx, min:mn, pass_rate:passRate, exc_count:exc,
    rank:rank, ranked:ranked, subjects:subjects, advice:advice
  };
}

function api(method, path, body){
  return new Promise(function(resolve){
    try{
      var db = dbLoad();
      var qIndex = path.indexOf('?');
      var route = qIndex>=0 ? path.substring(0,qIndex) : path;
      var query = qIndex>=0 ? path.substring(qIndex+1) : '';
      var ok = function(msg){ return {ok:true, msg:msg}; };
      var fail = function(msg){ return {ok:false, msg:msg}; };
      var res = fail('接口不存在');

      if(route === '/api/login' && method==='POST'){
        var u=(body.username||'').trim(), p=body.password||'', user=null;
        db.users.forEach(function(x){ if(x.username===u && x.password===p) user=x; });
        if(user){ var tk='local_'+Date.now(); try{sessionStorage.setItem(LS_TOKEN, JSON.stringify({token:tk,username:user.username,role:user.role}));}catch(e){}
          res = {ok:true, token:tk, username:user.username, role:user.role}; }
        else res = fail('用户名或密码错误');
      }
      else if(route === '/api/check'){
        var sv=null; try{sv=JSON.parse(sessionStorage.getItem(LS_TOKEN)||'null');}catch(e){}
        res = {ok: !!(sv && sv.token)};
      }
      else if(route === '/api/logout' && method==='POST'){
        try{sessionStorage.removeItem(LS_TOKEN);}catch(e){}
        res = ok();
      }
      else if(route === '/api/students' && method==='GET'){
        var kw = qsGet(query,'keyword').toLowerCase();
        var list = db.students.filter(function(s){
          return !kw || (s.name+' '+s.student_no+' '+s.class_name).toLowerCase().indexOf(kw)>=0;
        });
        res = {ok:true, data:list, total:db.students.length};
      }
      else if(route === '/api/students' && method==='POST'){
        if(!body.name){ res=fail('姓名不能为空'); }
        else{
          var s={id:db.nextStu++, name:body.name, student_no:body.student_no||'', gender:body.gender||'', class_name:body.class_name||'', phone:body.phone||''};
          db.students.push(s); dbSave(db); res=ok('学生添加成功');
        }
      }
      else if(route === '/api/student' && method==='PUT'){
        var id = parseInt(qsGet(query,'id'),10);
        var st=null; for(var i=0;i<db.students.length;i++) if(db.students[i].id===id){st=db.students[i];break;}
        if(!st) res=fail('未找到该学生');
        else{
          if(body.name) st.name=body.name;
          st.student_no=body.student_no||''; st.gender=body.gender||''; st.class_name=body.class_name||''; st.phone=body.phone||'';
          dbSave(db); res=ok('学生信息已更新');
        }
      }
      else if(route === '/api/student' && method==='DELETE'){
        var id = parseInt(qsGet(query,'id'),10);
        var idx=-1; for(var i=0;i<db.students.length;i++) if(db.students[i].id===id){idx=i;break;}
        if(idx<0) res=fail('未找到该学生');
        else{
          db.students.splice(idx,1);
          db.scores = db.scores.filter(function(s){return s.student_id!==id;});
          dbSave(db); res=ok('学生及其成绩已删除');
        }
      }
      else if(route === '/api/scores' && method==='GET'){
        var sid = parseInt(qsGet(query,'student_id'),10);
        var subj = qsGet(query,'subject');
        var list = db.scores.filter(function(s){
          return (!sid || s.student_id===sid) && (!subj || s.subject.indexOf(subj)>=0);
        }).map(function(s){ return scoreFull(db,s); });
        res = {ok:true, data:list};
      }
      else if(route === '/api/scores' && method==='POST'){
        var sid = parseInt(body.student_id,10), sc = parseFloat(body.score);
        if(!sid || !body.subject) res=fail('请选择学生并填写科目');
        else if(isNaN(sc)||sc<0||sc>100) res=fail('成绩需在 0-100 之间');
        else{
          db.scores.push({id:db.nextScore++, student_id:sid, subject:body.subject, score:sc, term:body.term||'', exam_date:body.exam_date||''});
          dbSave(db); res=ok('成绩录入成功');
        }
      }
      else if(route === '/api/score' && method==='DELETE'){
        var id = parseInt(qsGet(query,'id'),10);
        var idx=-1; for(var i=0;i<db.scores.length;i++) if(db.scores[i].id===id){idx=i;break;}
        if(idx<0) res=fail('未找到该记录');
        else{ db.scores.splice(idx,1); dbSave(db); res=ok('成绩记录已删除'); }
      }
      else if(route === '/api/enroll' && method==='POST'){
        if(!body.name || !body.subject) res=fail('姓名和科目不能为空');
        else{
          var sc = parseFloat(body.score);
          if(isNaN(sc)||sc<0||sc>100) res=fail('成绩需在 0-100 之间');
          else{
            var st=null;
            if(body.student_no) for(var i=0;i<db.students.length;i++) if(db.students[i].student_no===body.student_no){st=db.students[i];break;}
            if(!st && !body.student_no) for(var i=0;i<db.students.length;i++) if(db.students[i].name===body.name){st=db.students[i];break;}
            var isNew=false;
            if(!st){ st={id:db.nextStu++, name:'', student_no:'', gender:'', class_name:'', phone:''}; db.students.push(st); isNew=true; }
            st.name=body.name;
            if(body.student_no) st.student_no=body.student_no;
            if(body.gender) st.gender=body.gender;
            if(body.class_name) st.class_name=body.class_name;
            if(body.phone) st.phone=body.phone;
            db.scores.push({id:db.nextScore++, student_id:st.id, subject:body.subject, score:sc, term:body.term||'', exam_date:body.exam_date||''});
            dbSave(db);
            res={ok:true, student_id:st.id, created:isNew, msg:isNew?'学生及成绩已添加':'学生信息已更新，成绩已录入'};
          }
        }
      }
      else if(route === '/api/stats' && method==='GET'){
        var sum=0, pass=0, exc=0;
        db.scores.forEach(function(s){ sum+=s.score; if(s.score>=60)pass++; if(s.score>=90)exc++; });
        var cnt=db.scores.length;
        var subjMap={};
        db.scores.forEach(function(s){ if(!subjMap[s.subject]) subjMap[s.subject]={sum:0,n:0}; subjMap[s.subject].sum+=s.score; subjMap[s.subject].n++; });
        var subjects = Object.keys(subjMap).map(function(name){ return {name:name, avg:subjMap[name].sum/subjMap[name].n, count:subjMap[name].n}; });
        res = {ok:true, total_students:db.students.length, total_scores:cnt,
               avg:cnt?sum/cnt:0, pass_rate:cnt?pass*100/cnt:0, excellent_rate:cnt?exc*100/cnt:0, subjects:subjects};
      }
      else if(route === '/api/analysis' && method==='GET'){
        res = localAnalysis(db, parseInt(qsGet(query,'id'),10));
      }
      else if(route === '/api/ai' && method==='POST'){
        res = {ok:true, answer: localAI(db, body.question||'')};
      }
      else if(route === '/api/export' && method==='GET'){
        res = {students:db.students, scores:db.scores.map(function(s){return scoreFull(db,s);})};
      }

      resolve(res);
    }catch(e){ resolve({ok:false, msg:'本地数据错误: '+e.message}); }
  });
}"""

# 匹配原 api 函数整段（从 function api( 到其闭合的 } 后、loadAll 之前）
pattern = re.compile(r"/\* ---------- 数据层 ---------- \*/\nfunction api\(method, path, body\)\{.*?\n\}\n\nfunction loadAll", re.S)
if not pattern.search(html):
    raise SystemExit("ERROR: 未匹配到 api 函数段")

replacement = "/* ---------- 数据层：浏览器本地存储版 ---------- */\n" + NEW_API + "\n\nfunction loadAll"
html2 = pattern.sub(lambda m: replacement, html, count=1)

# 修改状态提示文案：已连接 -> 本地存储
html2 = html2.replace("<span id=\"statusText\">已连接</span>", "<span id=\"statusText\">本地存储</span>")
html2 = html2.replace("'已连接';", "'本地存储';")

open(dst, "w", encoding="utf-8").write(html2)
print("生成在线版:", dst)
print("原大小:", len(html), "新大小:", len(html2))
