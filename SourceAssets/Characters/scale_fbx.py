# Copia um FBX binario com todas as distancias multiplicadas por K (nada de escala em osso).
# Uso: python3 -I scale_fbx.py <pasta_de_saida_existente> <arquivo.fbx>...
# Na importacao no UE: escala 1.0; na malha, Convert Scene desligado; nas animacoes, ligado.
import sys,struct,zlib,array,os
K=1.8
def scale_file(src,dst):
    d=open(src,'rb').read(); ver=struct.unpack_from('<I',d,23)[0]; big=ver>=7500
    hdr='<QQQB' if big else '<IIIB'; hs=struct.calcsize(hdr); FM={'Y':'<h','C':'<B','B':'<B','I':'<i','F':'<f','D':'<d','L':'<q'}
    def node(o):
        end,n,pl,nl=struct.unpack_from(hdr,d,o)
        if end==0: return None,o+hs
        o+=hs; name=d[o:o+nl].decode(); o+=nl; props=[]
        for _ in range(n):
            t=chr(d[o]); o+=1
            if t in FM: props.append([t,struct.unpack_from(FM[t],d,o)[0]]); o+=struct.calcsize(FM[t])
            elif t in 'fdlibc':
                c,enc,cl=struct.unpack_from('<III',d,o); o+=12; raw=d[o:o+cl]; o+=cl
                if enc: raw=zlib.decompress(raw)
                props.append([t,array.array({'f':'f','d':'d','l':'q','i':'i','b':'b','c':'b'}[t],raw),enc])
            else:
                l=struct.unpack_from('<I',d,o)[0]; o+=4; props.append([t,d[o:o+l]]); o+=l
        kids=[]; nested=o<end
        while o<end:
            k,o=node(o)
            if k: kids.append(k)
        return [name,props,kids,nested],end
    o=27; top=[]
    while True:
        k,o=node(o)
        if not k: break
        top.append(k)
    tail=d[o:]
    def kid(n,name): return next((k for k in n[2] if k[0]==name),None)
    def walk(n):
        yield n
        for k in n[2]: yield from walk(k)
    t={k[0]:k for k in top}
    objs={n[1][0][1]:n for n in t['Objects'][2]}
    cons=[[p[1] for p in c[1]] for c in t['Connections'][2]]
    def mul_arr(p,idx=None):
        a=p[1]
        for i in (range(len(a)) if idx is None else idx): a[i]*=K
    # curvas de translacao
    tnodes={c[1] for c in cons if c[0]==b'OP' and c[3]==b'Lcl Translation'}
    curves={c[1] for c in cons if c[0]==b'OP' and c[2] in tnodes}
    for i in curves: mul_arr(kid(objs[i],'KeyValueFloat')[1][0])
    for i in tnodes:
        p70=kid(objs[i],'Properties70')
        if p70:
            for p in p70[2]:
                if p[1][0][1].startswith(b'd|'): p[1][4][1]*=K
    for n in walk(['',[],[t['Objects']]+([t['Definitions']] if 'Definitions' in t else []),True]):
        if n[0]=='P' and n[1][0][1] in (b'Lcl Translation',b'RotationPivot',b'ScalingPivot',b'RotationOffset',b'ScalingOffset',b'GeometricTranslation'):
            for p in n[1][4:7]: p[1]*=K
    for n in t['Objects'][2]:
        if n[0]=='Geometry' and kid(n,'Vertices'): mul_arr(kid(n,'Vertices')[1][0])
        # O Tripo exporta dois canais de UV e a textura foi feita para o segundo: troca para o primeiro.
        if n[0]=='Geometry':
            uvs=[k for k in n[2] if k[0]=='LayerElementUV']
            if len(uvs)==2:
                a,b=uvs
                for key in ('UV','UVIndex'):
                    x,y=kid(a,key),kid(b,key)
                    if x and y: x[1],y[1]=y[1],x[1]
        if n[0]=='Deformer':
            for key in ('Transform','TransformLink','TransformAssociateModel'):
                m=kid(n,key)
                if m: mul_arr(m[1][0],(12,13,14))
        if n[0]=='Pose':
            for pn in n[2]:
                if pn[0]=='PoseNode': mul_arr(kid(pn,'Matrix')[1][0],(12,13,14))
    out=bytearray(d[:27])
    def write(n):
        name,props,kids,nested=n
        start=len(out); out.extend(b'\0'*hs); out.extend(name.encode()); ps=len(out)
        for p in props:
            tp=p[0]; out.extend(tp.encode())
            if tp in FM: out.extend(struct.pack(FM[tp],p[1]))
            elif tp in 'fdlibc':
                raw=p[1].tobytes(); raw2=zlib.compress(raw,1) if p[2] else raw
                out.extend(struct.pack('<III',len(p[1]),p[2],len(raw2))); out.extend(raw2)
            else: out.extend(struct.pack('<I',len(p[1]))); out.extend(p[1])
        pl=len(out)-ps
        for k in kids: write(k)
        if nested: out.extend(b'\0'*hs)
        struct.pack_into(hdr,out,start,len(out),len(props),pl,len(name))
    for n in top: write(n)
    out.extend(b'\0'*hs); out.extend(tail)
    open(dst,'wb').write(out)
for f in sys.argv[2:]: scale_file(f,os.path.join(sys.argv[1],os.path.basename(f))); print('ok',os.path.basename(f))
