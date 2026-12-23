import http.server,sys,time
D=open(sys.argv[1],'rb').read()
class H(http.server.BaseHTTPRequestHandler):
    def log_message(s,*a): pass
    def do_GET(s):
        if s.path=='/nada': s.send_error(404); return
        s.send_response(200); s.send_header('Content-Length',str(len(D))); s.end_headers()
        for i in range(0,len(D),len(D)//10+1):
            try: s.wfile.write(D[i:i+len(D)//10+1]); s.wfile.flush()
            except OSError: return
            time.sleep(1 if s.path=='/lento' else .08)
srv=http.server.ThreadingHTTPServer(('127.0.0.1',8931),H); srv.timeout=1
e=time.time()+100
while time.time()<e: srv.handle_request()
