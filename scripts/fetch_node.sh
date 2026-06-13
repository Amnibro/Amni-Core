#!/usr/bin/env bash
# Fetch stock Alpine Node + its shared-library closure and stage into build/efi_boot
# for the dynamic-exec bring-up (binaries are NOT committed to git -- this reproduces them).
# Usage: bash scripts/fetch_node.sh   (run AFTER scripts/build_all.sh, which rebuilds efi_boot)
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DL="$ROOT/build/node_dl"
BASE="https://dl-cdn.alpinelinux.org/alpine/v3.21/main/x86_64"
P="$ROOT/build/efi_boot/EFI/amni/programs"
mkdir -p "$DL"; cd "$DL"
if [ ! -f root/usr/bin/node ]; then
  echo "fetch_node: downloading APKINDEX + nodejs + dep apks..."
  curl -sL -o idx.tar.gz "$BASE/APKINDEX.tar.gz"; tar -xzf idx.tar.gz
  NV=$(awk -v RS='' '/(^|\n)P:nodejs\n/' APKINDEX | grep -aoE "^V:[^ ]+" | head -1 | sed 's/^V://')
  mkdir -p root; curl -sL -o nodejs.apk "$BASE/nodejs-$NV.apk"; tar -xzf nodejs.apk -C root
  NEED="libada.so.2 libbrotlidec.so.1 libbrotlienc.so.1 libcares.so.2 libcrypto.so.3 libgcc_s.so.1 libicui18n.so.74 libicuuc.so.74 libnghttp2.so.14 libsimdjson.so.23 libsimdutf.so.11 libsqlite3.so.0 libssl.so.3 libstdc++.so.6 libz.so.1 libzstd.so.1"
  for so in $NEED; do
    pkg=$(awk -v RS='' -v S="so:$so=" 'index($0,S){print}' APKINDEX | grep -aoE "^P:[^ ]+" | head -1 | sed 's/^P://')
    ver=$(awk -v RS='' -v PP="P:$pkg" 'index($0,PP"\n"){print}' APKINDEX | grep -aoE "^V:[^ ]+" | head -1 | sed 's/^V://')
    [ -n "$pkg" ] && { curl -sL -o "$pkg.apk" "$BASE/$pkg-$ver.apk" && tar -xzf "$pkg.apk" -C root; }
  done
fi
echo "fetch_node: staging node + libs (sonames) into $P ..."
mkdir -p "$P/usr/bin" "$P/usr/lib" "$P/lib"
cp -f root/usr/bin/node "$P/usr/bin/node"
# ld.so searches /lib first -- stage the libs there (also /usr/lib for completeness)
for f in $(find root -name "lib*.so.*" -type f); do
  base=$(basename "$f"); soname=$(echo "$base" | sed -E 's/(\.so\.[0-9]+)\..*/\1/')
  cp -f "$f" "$P/lib/$soname"; cp -f "$f" "$P/usr/lib/$soname"
done
# musl default ld search path includes /usr/lib; also drop a config to be explicit
mkdir -p "$P/etc"; printf '/lib:/usr/lib\n' > "$P/etc/ld-musl-x86_64.path"
printf 'AMNIENV=envpass17\nANTHROPIC_API_KEY=sk-amni-dummy-17\nSSL_CERT_FILE=/etc/ca.pem\nNODE_EXTRA_CA_CERTS=/etc/ca.pem\n' > "$P/etc/amni_env"
CACERT="$HOME/AppData/Local/Programs/Python/Python312/Lib/site-packages/certifi/cacert.pem"; [ -f "$CACERT" ] && cp -f "$CACERT" "$P/etc/ca.pem" && echo "fetch_node: staged /etc/ca.pem ($(stat -c%s "$P/etc/ca.pem") bytes CA bundle)"
printf 'const fs=require("fs");fs.writeSync(1,"amni-sync:"+(1+16)+"\\n");fs.writeFileSync("/amni_rt.txt","fs-roundtrip-"+(16+1));const back=fs.readFileSync("/amni_rt.txt","utf8");console.log("amni-fs:"+back);setTimeout(()=>{console.log("amni-timer:"+(16+1));},50);console.log("amni-node-js:"+(1+16));
' > "$P/thello.js"
printf 'const crypto=require("crypto");const h=crypto.createHash("sha256").update("amni-core").digest("hex");console.log("amni-crypto:"+h.slice(0,8));const r=crypto.randomBytes(8).toString("hex");console.log("amni-rand:"+(r.length===16?17:0));const hm=crypto.createHmac("sha256","k").update("x").digest("hex");console.log("amni-hmac:"+hm.slice(0,4));console.log("amni-node2-js:"+(1+16));
' > "$P/thello2.js"
printf 'const y=new Date().getUTCFullYear();console.log("amni-clock-year:"+y);console.log("amni-clock-ok:"+(y>=2025?17:0));
' > "$P/thello4.js"
printf 'const fs=require("fs");try{fs.mkdirSync("/cfgtest");}catch(e){}let w=0,rn=0;try{fs.writeFileSync("/cfgtest/t.json",JSON.stringify({a:1+16}));w=1;}catch(e){console.log("amni-cfg-werr:"+e.code);}let b="";try{b=fs.readFileSync("/cfgtest/t.json","utf8");}catch(e){console.log("amni-cfg-rerr:"+e.code);}console.log("amni-cfg:"+b);try{fs.writeFileSync("/cfgtest/t2.json","X");fs.renameSync("/cfgtest/t2.json","/cfgtest/t3.json");rn=1;}catch(e){console.log("amni-rename-err:"+e.code);}console.log("amni-cfg-ok:"+((w&&b==="{\\"a\\":17}")?17:0)+" rename:"+rn);
' > "$P/thello5.js"
printf 'const fs=require("fs");fs.writeSync(1,"rn-start\\n");try{fs.writeFileSync("/rn.tmp",JSON.stringify({a:1+16}));fs.writeSync(1,"rn-wrote\\n");fs.renameSync("/rn.tmp","/rn.json");fs.writeSync(1,"rn-renamed\\n");const b=fs.readFileSync("/rn.json","utf8");fs.writeSync(1,"amni-rename:"+(b==="{\\"a\\":17}"?17:0)+":"+b+"\\n");}catch(e){fs.writeSync(1,"amni-rn-err:"+(e.code||e.message)+"\\n");}
' > "$P/thello6.js"
printf 'const fs=require("fs");fs.writeSync(1,"amni-env:"+(process.env.AMNIENV||"none")+":key="+(process.env.ANTHROPIC_API_KEY?process.env.ANTHROPIC_API_KEY.slice(0,11):"none")+"\\n");
' > "$P/thello7.js"
printf 'const{execFileSync}=require("child_process");try{const o=execFileSync("/bin/busybox",["echo","spawn17"]).toString();console.log("amni-spawn:"+o.trim());}catch(e){console.log("amni-spawn-err:"+(e.code||e.message||"").toString().slice(0,40));}console.log("amni-node3-js:"+(1+16));
' > "$P/thello3.js"
printf 'const{spawnSync}=require("child_process");const fs=require("fs");fs.writeSync(1,"sp-start\\n");try{const r=spawnSync("/bin/busybox",["echo","amni-spawn-42"],{timeout:5000});fs.writeSync(1,"sp-rc="+r.status+" sig="+r.signal+" err="+(r.error?(r.error.code||r.error.message):"none")+" out="+(r.stdout?JSON.stringify(r.stdout.toString()):"null")+"\\n");}catch(e){fs.writeSync(1,"sp-throw:"+(e.code||e.message)+"\\n");}
' > "$P/thello_spawn.js"
printf 'const fs=require("fs");const crypto=require("crypto");const cfg={name:"amni-core",prime:17,nums:[1,16,17,34]};fs.writeFileSync("/app.json",JSON.stringify(cfg));const back=JSON.parse(fs.readFileSync("/app.json","utf8"));const sum=back.nums.reduce((a,b)=>a+b,0);const sha=crypto.createHash("sha256").update(back.name).digest("hex");const hmac=crypto.createHmac("sha256","key17").update(JSON.stringify(back)).digest("hex");const buf=Buffer.from(back.name);const b64=buf.toString("base64");const ok=(sum===68)&&(back.prime===17)&&(buf.length===9)&&(sha.length===64)&&(hmac.length===64)&&(b64==="YW1uaS1jb3Jl");console.log("nodeapp-17 composed-app fs+json+crypto+buffer sum="+sum+" sha8="+sha.slice(0,8)+" hmac8="+hmac.slice(0,8)+" b64="+b64+" ok="+(ok?17:0));
' > "$P/thello_app.js"
printf 'const https=require("https");console.log("amni-wan-start");const req=https.get({host:"1.1.1.1",port:443,path:"/",rejectUnauthorized:false},(res)=>{let n=0;res.on("data",(c)=>{n+=c.length;});res.on("end",()=>{console.log("nodewan-17 real-internet-https status="+res.statusCode+" bytes="+n+" ok="+(res.statusCode>0?17:0));});});req.on("error",(e)=>{console.log("amni-wan-err:"+((e.code||e.message||"")+"").slice(0,50));});req.setTimeout(15000,()=>{console.log("amni-wan-timeout");req.destroy();});
' > "$P/thello_wan.js"
printf 'const https=require("https");console.log("amni-ca-start");const host="example.com";const req=https.get({host:host,port:443,path:"/"},(res)=>{let n=0;res.on("data",(c)=>{n+=c.length;});res.on("end",()=>{console.log("nodecahttps-17 ca-validated-named-https status="+res.statusCode+" host="+host+" bytes="+n+" ok="+(res.statusCode>0?17:0));});});req.on("error",(e)=>{console.log("amni-ca-err:"+((e.code||e.message||"")+"").slice(0,60));});req.setTimeout(20000,()=>{console.log("amni-ca-timeout");req.destroy();});
' > "$P/thello_cahttps.js"
printf 'const tls=require("tls");console.log("amni-ca-roots:"+(tls.rootCertificates?tls.rootCertificates.length:-1)+" sslcf="+(process.env.SSL_CERT_FILE||"none")+" extra="+(process.env.NODE_EXTRA_CA_CERTS||"none"));
' > "$P/thello_caroots.js"
printf 'const tls=require("tls");const s=tls.connect({host:"example.com",port:443,servername:"example.com",rejectUnauthorized:false},()=>{let c=s.getPeerCertificate(true);let depth=0,cur=c;const seen={};while(cur&&cur.fingerprint&&!seen[cur.fingerprint]){seen[cur.fingerprint]=1;depth++;cur=cur.issuerCertificate;}console.log("amni-chain:depth="+depth+" auth="+s.authorized+" err="+(s.authorizationError||"none")+" subj="+(c.subject?c.subject.CN:"?")+" iss="+(c.issuer?c.issuer.CN:"?"));s.end();});s.on("error",(e)=>{console.log("amni-chain-err:"+(e.code||e.message));});s.setTimeout(20000,()=>{console.log("amni-chain-timeout");s.destroy();});
' > "$P/thello_chain.js"
printf 'const https=require("https");console.log("amni-api-start");const body=JSON.stringify({model:"claude-3-5-haiku-20241022",max_tokens:16,messages:[{role:"user",content:"hi"}]});const req=https.request({host:"api.anthropic.com",port:443,path:"/v1/messages",method:"POST",headers:{"content-type":"application/json","x-api-key":process.env.ANTHROPIC_API_KEY||"none","anthropic-version":"2023-06-01","content-length":Buffer.byteLength(body)}},(res)=>{let d="";res.on("data",(c)=>{d+=c;});res.on("end",()=>{let typ="";try{var j=JSON.parse(d);typ=j.error?j.error.type:"";}catch(e){}console.log("nodeapi-17 real-claude-api status="+res.statusCode+" errtype="+typ+" len="+d.length+" ok="+(res.statusCode>0?17:0));});});req.on("error",(e)=>{console.log("amni-api-err:"+((e.code||e.message||"")+"").slice(0,60));});req.setTimeout(20000,()=>{console.log("amni-api-timeout");req.destroy();});req.write(body);req.end();
' > "$P/thello_api.js"
printf 'const http=require("http");console.log("amni-net-start");http.get("http://10.0.2.2:8099/",(res)=>{let d="";res.on("data",(c)=>{d+=c;});res.on("end",()=>{console.log("amni-http:"+res.statusCode+":len"+d.length);});}).on("error",(e)=>{console.log("amni-http-err:"+e.code);});
' > "$P/thello_net.js"
printf 'const https=require("https");console.log("amni-tls-start");const req=https.get({host:"10.0.2.2",port:8443,path:"/",rejectUnauthorized:false},(res)=>{let d="";res.on("data",(c)=>{d+=c;});res.on("end",()=>{console.log("amni-tls:"+res.statusCode+":"+d.slice(0,40));});});req.on("error",(e)=>{console.log("amni-tls-err:"+e.code+":"+(e.message||"").slice(0,60));});req.setTimeout(20000,()=>{console.log("amni-tls-timeout");req.destroy();});
' > "$P/thello_tls.js"
[ -f "$ROOT/build/untrusted/untrusted.crt" ] && cp -f "$ROOT/build/untrusted/untrusted.crt" "$P/untrusted.crt"
[ -f "$ROOT/build/amnipki/ca.crt" ] && cp -f "$ROOT/build/amnipki/ca.crt" "$P/amni_ca.crt"
printf 'const https=require("https"),fs=require("fs");function rl(p){try{return fs.readFileSync(p).length;}catch(e){return -1;}}console.log("amni-lens ca="+rl("/amni_ca.crt")+" unt="+rl("/untrusted.crt")+" th="+rl("/thello_tls.js"));let ca=null;try{ca=fs.readFileSync("/amni_ca.crt");}catch(e){}console.log("amni-ca-len:"+(ca?ca.length:0));const o={host:"10.0.2.2",port:8443,path:"/",rejectUnauthorized:true,ca:ca?[ca]:undefined};const req=https.get(o,function(res){let d="";res.on("data",function(c){d+=c;});res.on("end",function(){console.log("amni-tls2:"+res.statusCode);});});req.on("error",function(e){console.log("amni-tls2-err:"+e.code);});req.setTimeout(20000,function(){console.log("amni-tls2-timeout");req.destroy();});
' > "$P/thello_tls2.js"
CC="$ROOT/build/claude_code_stage"
if [ ! -f "$CC/musl/package/claude" ]; then
  echo "fetch_node: downloading @anthropic-ai/claude-code-linux-x64-musl (the REAL native Claude Code)..."
  mkdir -p "$CC"; cd "$CC"
  TGZ=$(curl -sL "https://registry.npmjs.org/@anthropic-ai/claude-code-linux-x64-musl/latest" | python -c "import sys,json;print(json.load(sys.stdin)['dist']['tarball'])")
  curl -sL -o claude-musl.tgz "$TGZ"
  mkdir -p musl; tar -xzf claude-musl.tgz -C musl
fi
cp -f "$CC/musl/package/claude" "$P/usr/bin/claude"
echo "fetch_node: staged REAL Claude Code ($(stat -c%s "$P/usr/bin/claude") bytes, linux-x64-musl ET_EXEC)"
if [ ! -f "$CC/js/package/cli.js" ]; then
  echo "fetch_node: downloading JS-era claude-code 2.1.112 (last pure-JS version)..."
  cd "$CC"; curl -sL -o cc-js.tgz "https://registry.npmjs.org/@anthropic-ai/claude-code/-/claude-code-2.1.112.tgz"
  mkdir -p js; tar -xzf cc-js.tgz -C js
fi
mkdir -p "$P/claude"
cp -f "$CC/js/package/cli.js" "$P/claude/cli.js"
cp -f "$CC/js/package/package.json" "$P/claude/package.json"
echo "fetch_node: staged JS-era Claude Code 2.1.112 ($(stat -c%s "$P/claude/cli.js") bytes cli.js)"
RG="$CC/js/package/vendor/ripgrep/x64-linux/rg"
if [ -f "$RG" ]; then cp -f "$RG" "$P/usr/bin/rg"; printf 'the quick brown fox\nNEEDLE seventeen 17\njumps over\nanother NEEDLE here\nlazy dog\n' > "$P/rghay.txt"; mkdir -p "$P/rgtree/a" "$P/rgtree/b/sub"; printf 'alpha line\nNEEDLE in a1\nomega\n' > "$P/rgtree/a/a1.txt"; printf 'no match here\njust text\n' > "$P/rgtree/a/a2.txt"; printf 'beta\nplain\n' > "$P/rgtree/b/b1.txt"; printf 'deep file\nNEEDLE in deep sub\ntail\n' > "$P/rgtree/b/sub/deep.txt"; printf 'pear\napple\ncherry\nbanana\napple\n' > "$P/sorthay.txt"; echo "fetch_node: staged ripgrep ($(stat -c%s "$P/usr/bin/rg") bytes static-PIE) + rghay.txt + rgtree/ + sorthay.txt"; fi
echo "fetch_node: staged node ($(stat -c%s "$P/usr/bin/node") bytes) + $(ls "$P/usr/lib" | wc -l) libs"
