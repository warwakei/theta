import {readFileSync,writeFileSync} from 'node:fs'
import {execFileSync} from 'node:child_process'
const tag=process.argv[2]
if(!/^preview-[a-f0-9]{8}$/.test(tag)) throw Error('Expected preview-<8 hex digits>')
const gh=(...args)=>execFileSync('gh',args,{encoding:'utf8'})
const repo='warwakei/theta'
const release=JSON.parse(gh('release','view',tag,'-R',repo,'--json','assets,isDraft,isPrerelease'))
const zip=release.assets.find(a=>a.name==='Theta-Live.zip')
if(release.isDraft || !release.isPrerelease || !zip || zip.state!=='uploaded')throw Error('Missing published ISO')
const hashes=gh('release','download',tag,'-R',repo,'-p','SHA256SUMS.txt','-O','-')
const hash=hashes.slice(0,64)
if(!/^[a-f0-9]{64}  Theta-Live-GNOME-x86_64\.iso\n$/.test(hashes) || !hash.startsWith(tag.slice(8))) throw Error('Invalid checksum file')
const index='site/dist/index.html'
const html=readFileSync(index,'utf8').replace(/Build [a-f0-9]{8}　·　ISO　·　[0-9.]+ GB/,'Build '+tag.slice(8)+'　·　ISO　·　'+(Number(process.argv[3])/1e9).toFixed(2)+' GB')
.replace(/Theta build [a-f0-9]{8}/,'Theta build '+tag.slice(8))
.replace(/https:\/\/github.com\/warwakei\/theta\/releases\/download\/preview-[a-f0-9]{8}\/Theta-Live.zip/,zip.url)
.replace(/id="digest">[a-f0-9]{64}/,'id="digest">'+hash)
.replace('Already installed?', 'GNOME updates included.')
.replace('The 31e78140 ISO requires','This image includes the signed GNOME update channel. Only the earlier 31e78140 ISO requires')
if(!html.includes(zip.url)||!html.includes(hash)||html.includes('NaN GB'))throw Error('Missing release info')
writeFileSync(index,html)
writeFileSync('site/dist/SHA256SUMS.txt',hashes)
