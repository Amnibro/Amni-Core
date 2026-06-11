#!/usr/bin/env bash
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
D="$ROOT/build/amnipki"
mkdir -p "$D"
export MSYS_NO_PATHCONV=1
if [ ! -f "$D/server.crt" ]; then
  openssl req -x509 -newkey rsa:2048 -keyout "$D/ca.key" -out "$D/ca.crt" -days 3650 -nodes -subj "/CN=Amni Core Root CA" -addext "basicConstraints=critical,CA:TRUE" -addext "keyUsage=critical,keyCertSign,cRLSign" >/dev/null 2>&1
  openssl req -newkey rsa:2048 -keyout "$D/server.key" -out "$D/server.csr" -nodes -subj "/CN=amni-core" >/dev/null 2>&1
  printf "subjectAltName=IP:10.0.2.2\nbasicConstraints=CA:FALSE\nkeyUsage=digitalSignature,keyEncipherment\nextendedKeyUsage=serverAuth\n" > "$D/ext.cnf"
  openssl x509 -req -in "$D/server.csr" -CA "$D/ca.crt" -CAkey "$D/ca.key" -CAcreateserial -out "$D/server.crt" -days 825 -extfile "$D/ext.cnf" >/dev/null 2>&1
  echo "gen_amni_pki: created CA + server cert (SAN=IP:10.0.2.2)"
else
  echo "gen_amni_pki: present"
fi
