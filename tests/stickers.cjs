// All names and credentials below are synthetic fixtures.
// Checks the sticker maker reads the board's own output and draws a sound grid.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const src=fs.readFileSync(path.join(__dirname,'../tools/stickers.html'),'utf8').split('<script>')[1].split('</script>')[0].split('const $=id=>')[0];
const {qr,parse,wifi}=new Function(src+'return {qr,parse,wifi}')();
const one=parse('noise\nBox Wi-Fi: XmasBox-0A1B2C    Password: ABCDEFGHJKLM2345    http://192.168.4.1/\nBox Wi-Fi: XmasBox-0A1B2C    Password: ABCDEFGHJKLM2345\nXmasBox-FFFFFF ZZZZZZZZ99999999');
assert.deepEqual(one.map(c=>c.name),['XmasBox-0A1B2C','XmasBox-FFFFFF']);
assert.equal(wifi(one[0]),'WIFI:T:WPA;S:XmasBox-0A1B2C;P:ABCDEFGHJKLM2345;;');
assert.equal(parse('Password: short').length,0);
const grid=qr(wifi(one[0]));
assert(grid.length===33&&grid.every(r=>r.length===33&&r.every(v=>v===0||v===1)));
assert.throws(()=>qr('x'.repeat(63)));
console.log('Sticker tests passed');
