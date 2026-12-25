import sys; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from pit import *
from scipy.signal import butter,sosfiltfilt,welch
def life(f):
    x=load(f)[:48000*58]; b=lambda lo,hi,w: 10*np.log10(np.convolve(sosfiltfilt(butter(3,(lo,hi),'band',fs=48000,output='sos'),x)**2,np.ones(w)/w,'same')[::240]+1e-13)
    T=b(170,480,960); H=b(3000,7000,480); M=b(1300,3000,480); on=T>T.max()-22; st=[i for i in range(40,len(on)-300) if on[i] and not on[max(0,i-60):i].any()]; print('==',f,'phrases',len(st))
    R=[]
    for i in st:
        ref=np.median(H[i:i+600][on[i:i+600]]); R.append([H[max(0,i+k-5):i+k+5].mean()-ref for k in (-30,-15,0,10,20,40,60,100,160,240,400,560)])
    print(' air against its own middle, s from tone start (-.15 -.07 0 .05 .1 .2 .3 .5 .8 1.2 2 2.8):',np.median(R,0).round(0).astype(int).tolist() if R else '')
    held=np.convolve(on,np.ones(100),'same')>=100
    for n,E in (('air 3-7k',H),('mid 1.3-3k',M),('tone',T)):
        q=E-np.convolve(E,np.ones(400)/400,'same'); q=q[held]; fr,P=welch(q,200,nperseg=256); bands=[np.sqrt(np.trapezoid(P[(fr>=a)&(fr<c)],fr[(fr>=a)&(fr<c)])).round(2) for a,c in ((.7,2),(2,5),(5,10),(10,25),(25,60))]; print(f'  {n:10s} moves dB: whole {q.std():.1f}  by speed .7-2/2-5/5-10/10-25/25-60 Hz',bands)
    a,t=H[held],T[held]; print('  air follows the tone: slope dB/dB',np.polyfit(t,a,1)[0].round(2),'corr',np.corrcoef(t,a)[0,1].round(2),' air 3-7k below tone: loud',np.median((a-t)[t>np.percentile(t,70)]).round(0),'soft',np.median((a-t)[t<np.percentile(t,30)]).round(0),' quartiles of air',np.percentile(a-np.median(a),[5,25,75,95]).round(0))
for f in sys.argv[1:]: life(f)
