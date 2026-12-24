from h import *
import h, random
setup('src/fr3/source/ui/ui_scrns/ui_ntgli.c')
h.__dict__.update({k:v for k,v in globals().items() if k in ('match','SRC','small','shape')})
a=0x4cecb0; b=body(a); rnd=random.Random(int(sys.argv[1])); V={'base':b}
def ch(*x): return rnd.choice(x)
def ind(t): return ''.join('\t'+l+'\n' for l in t.rstrip('\n').split('\n'))
def loop(v,n,B,start='0'):
    k=ch(0,0,1,2,3)
    if k==0: return 'for (%s = %s; %s < %s; %s++)\n%s'%(v,start,v,n,v,('{\n'+ind(B)+'}\n') if B.count('\n')>1 else ind(B))
    if k==1: return '%s = %s;\nwhile (%s < %s)\n{\n%s\t%s++;\n}\n'%(v,start,v,n,ind(B),v)
    if k==2: return '%s = %s;\nif (%s < %s)\n{\n\tdo\n\t{\n%s\t\t%s++;\n\t} while (%s < %s);\n}\n'%(v,start,v,n,ind(ind(B)),v,v,n)
    return 'for (%s = %s; %s != %s; %s++)\n{\n%s}\n'%(v,start,v,n,v,ind(B)) if n=='NUM_GAMES' else loop(v,n,B,start)
while len(V)<int(sys.argv[2]):
    decl=[]; vs=[ch('i','i','j','number','game'),ch('i','i','j','k'),ch('i','i','j','k','number')]
    if vs[1]=='number': continue
    ses=ch('session','session','session','two')
    def item(v,fn):
        k=ch(0,0,0,1)
        if k and fn==0: return '{\n\tUI_OBJECT *object = game_list_info[%s];\n\n\tfn_set_ui_object_item_number[object->type](object, 0);\n}\n'%v
        if fn==0: return 'fn_set_ui_object_item_number[game_list_info[%s]->type](game_list_info[%s], 0);\n'%(v,v)
        if k: return '{\n\tUI_OBJECT *object = game_list_info[%s];\n\n\tclear_net_game_list_game(object);\n}\n'%v
        return 'clear_net_game_list_game(game_list_info[%s]);\n'%v
    E=loop(vs[0],'NUM_GAMES',item(vs[0],0))
    n='number'; v3=vs[2]; cnt='number'
    if v3=='number': cnt='count'
    m=ch(0,1,2,3,4)
    if m==0: M='%s = func_433f40(search);\nif (%s > NUM_GAMES)\n\t%s = NUM_GAMES;\n'%(cnt,cnt,cnt)
    elif m==1: M='%s = func_433f40(search);\n%s = %s > NUM_GAMES ? NUM_GAMES : %s;\n'%(cnt,cnt,cnt,cnt)
    elif m==2: M='%s = func_433f40(search);\n%s = %s < NUM_GAMES ? %s : NUM_GAMES;\n'%(cnt,cnt,cnt,cnt)
    elif m==3: M='%s = func_433f40(search);\nif (%s >= NUM_GAMES)\n\t%s = NUM_GAMES;\n'%(cnt,cnt,cnt)
    else: M='total = func_433f40(search);\n%s = total > NUM_GAMES ? NUM_GAMES : total;\n'%cnt; decl.append('int total;')
    C=loop(vs[1],'NUM_GAMES',item(vs[1],1))
    k=ch(0,0,1,2,3,4,5)
    G='session = func_433f90(search);\n'; X='set_net_game_list_game(%s, session);\n'%v3; N='session = func_433fa0(search, session);\n'
    decl.append('NETWORK_SESSION *session;')
    if k==1: X='if (session)\n{\n\t'+X+'\t'+N+'}\n'; N=''
    if k==2: decl.append('NETWORK_SESSION *next;'); X='next = func_433fa0(search, session);\n'+X; N='session = next;\n'; 
    if k==3: decl.append('NETWORK_SESSION *next;'); N='next = func_433fa0(search, session);\nsession = next;\n'
    if k==4: X='{\n\tNETWORK_SESSION *this_session = session;\n\n\tset_net_game_list_game(%s, this_session);\n\tsession = func_433fa0(search, this_session);\n}\n'%v3; N=''
    if k==5: G='session = NULL;\n'; X='session = %s ? func_433fa0(search, session) : func_433f90(search);\n'%v3+X; N=''
    S=loop(v3,cnt,X+N)
    if ch(0,0,1): C='session = NULL;\n'+C
    if ch(0,0,0,1): G='session = 0;\n'+G
    r=ch(0,0,1,2,3)
    body2=M+C+G+S
    if ch(0,0,0,1): body2=C+M+G+S if 0 else body2
    if r==0: T='if (!search)\n{\n'+ind(E)+'\treturn;\n}\n'+body2
    elif r==1: T='if (!search)\n{\n'+ind(E)+'}\nelse\n{\n'+ind(body2)+'}\n'
    elif r==2: T='if (search)\n{\n'+ind(body2)+'}\nelse\n{\n'+ind(E)+'}\n'
    else: T='if (search)\n{\n'+ind(body2)+'\treturn;\n}\n'+E
    used=[x for x in ('i','j','k','number','count','game') if re.search(r'\b%s\b'%x,T)]
    decl+=['int %s;'%x for x in used]
    sr=ch(0,0,1)
    decl.append('NETWORK_SESSION_SEARCH *search%s;'%('' if sr else ' = func_492a10()'))
    if sr: T='search = func_492a10();\n'+T
    rnd.shuffle(decl)
    t='void update_net_game_list(void)\n{\n'+ind('\n'.join(decl))+'\n'+ind(T)+'}\n'; V[t]=t
o=go(a,V,top=0); print(collections.Counter(int(r[0]//200) for r in o).most_common(12), sum(r[0]==9999 for r in o)); print(o[0][0],o[0][2]); h.show(a,o[0][2])
Z=sorted((r for r in o if r[0]<1),key=lambda r:(('if (search)' in r[2]),len(r[2]))); print(len(Z))
for r in Z[:3]: print(r[2])
print('no NULL session', [r[2] for r in Z if 'session = NULL' not in r[2] and 'session = 0' not in r[2]][:1])
