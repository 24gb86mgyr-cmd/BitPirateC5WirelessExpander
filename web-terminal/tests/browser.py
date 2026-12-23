import http.server,threading,os
from playwright.sync_api import sync_playwright
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
srv=http.server.ThreadingHTTPServer(('127.0.0.1',0),http.server.SimpleHTTPRequestHandler)
threading.Thread(target=srv.serve_forever,daemon=True).start()
with sync_playwright() as pw:
 b=pw.chromium.launch()
 p=b.new_page(viewport={'width':1174,'height':750})
 p.set_default_timeout(9000)
 errs=[]
 p.on('pageerror',lambda e:errs.append(str(e)))
 p.add_init_script("""let serial=new EventTarget();window.writes='';serial.requestPort=async()=>({open:async o=>{window.opts=o},close:async()=>{},getInfo:()=>({}),readable:new ReadableStream({start(c){window.recv=t=>c.enqueue(new TextEncoder().encode(t))}}),writable:new WritableStream({write(bytes){window.writes+=new TextDecoder().decode(bytes)}})});Object.defineProperty(navigator,'serial',{value:serial});""")
 p.goto('http://127.0.0.1:%d/'%srv.server_port)
 p.wait_for_timeout(390)
 print(errs,flush=True)
 p.screenshot(path='/tmp/launch.png')
 p.click('#connectButton')
 p.wait_for_function('!document.querySelector("#wexpButton").disabled')
 assert p.evaluate('writes')==''
 assert p.evaluate('opts.baudRate')==115200
 p.evaluate("recv('HIZ> ')")
 p.click('#wexpButton')
 p.wait_for_function("writes==='mode wexp\\r'")
 p.evaluate("recv('mode wexp\\r\\nWEXP> ')")
 p.keyboard.type('ping')
 p.keyboard.press('Enter')
 p.wait_for_function("writes==='mode wexp\\rping\\r'")
 p.evaluate("recv('ping\\r\\nPONG\\r\\nWEXP> ')")
 with p.expect_download() as evt:p.click('#downloadButton')
 assert 'PONG' in evt.value.path().read_text()
 p.click('#clearButton')
 p.click('#connectButton')
 p.wait_for_function('document.querySelector("#wexpButton").disabled')
 p.click('#configButton')
 assert p.locator('#configPanel').is_visible()
 p.keyboard.press('Escape')
 assert not errs,errs
 p.set_viewport_size({'width':390,'height':720})
 p.wait_for_timeout(240)
 assert p.evaluate('document.body.scrollWidth')<=390
 p.screenshot(path='/tmp/mobile.png')
 print('PASS',p.evaluate('writes'))
 b.close()
