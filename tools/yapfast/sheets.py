"""Puts captures of Yapfast (reference.py) and of ui_gallery side by side in target/comparacion.

Render the "ref-" sections first: target/ui-gallery target/g SECTION, and the same with
GALLERY_SIZE=960x600 into target/g6. The names on the left are captures taken with reference.py.
"""
import os
from PIL import Image,ImageDraw,ImageFont
r=os.path.expanduser('~/.cache/bloodycord/yapfast/state/shots/'); base='target/'
def sheet(out,size,folder,pairs):
    w,h=size; f=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',22)
    W=Image.new('RGB',(w*2+12,(h+36)*len(pairs)),(40,40,48)); d=ImageDraw.Draw(W)
    for i,(t,a,b) in enumerate(pairs):
        y=i*(h+36); d.text((8,y+5),'Yapfast: '+t,font=f,fill='white'); d.text((w+20,y+5),'Bloodycord: '+t,font=f,fill='white')
        W.paste(Image.open(r+a+'.png').convert('RGB').resize(size),(0,y+36)); W.paste(Image.open(base+folder+'/'+b+'.png').convert('RGB').resize(size,Image.LANCZOS),(w+12,y+36))
    os.makedirs('target/comparacion',exist_ok=True); W.save('target/comparacion/'+out+'.png')
P=lambda s:[tuple(x.split(':')) for x in s.split(',')]
sheet('960-amigos-y-mensajes',(960,600),'g6',P('amigos:n-all:ref-friends,anadir:n-add:ref-friends-add,bloqueados:n-blocked:ref-friends-blocked,solicitudes:n-requests:ref-requests,menu de persona:n-person-menu:ref-person-menu,directo:n-dm:ref-dm'))
sheet('960-servidor-perfil-ajustes',(960,600),'g6',P('canal:n-general:ref-general,menu de mensaje:n-menu:ref-menu,cuenta:n-account:ref-account,estado:n-status:ref-status,perfil completo:n-full:ref-full,mi cuenta:n-settings:ref-set-account,busqueda:n-search:ref-set-search'))
sheet('1280-ajustes',(1280,800),'g',P('apariencia:p-appear:ref-set-appearance,temas:p-themes:ref-set-themes,accesibilidad:p-access:ref-set-accessibility,ventana:p-window:ref-set-window,streamer:p-streamer:ref-set-streamer'))
sheet("1280-ajustes-2",(1280,800),"g",P("discord:s-discord:ref-set-discord,mensajes:s-messages:ref-set-messages,notificaciones:s-notif:ref-set-notifications,idioma:z-lang:ref-set-language,avanzado:z-advanced:ref-set-advanced,acerca de:z-about:ref-set-about,perfiles:s-profiles:ref-profiles"))
sheet('1280-mensajes',(1280,800),'g',P('canal:c-general:ref-general,barra:c-hover:ref-hover,editar:c-edit:ref-edit,borrar:c-delete:ref-delete,fijados:c-pins:ref-pins'))
