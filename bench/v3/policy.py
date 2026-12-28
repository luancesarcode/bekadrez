import numpy as np
data=np.load('train/examples.npz')
X,Y,N,cut=[data[k] for k in ('X','Y','N','cut')]
cut=int(cut)
print(len(Y),cut,len(X))
starts=np.cumsum(N)-N
rng=np.random.default_rng(32)
params={k:rng.normal(0,.105,dims).astype('f') for k,dims in dict(query=(64,4),keyW=(64,4),valueW=(64,8),ff=(72,64),headW=(64,1)).items()}
q,k,v,w,u=params.values()
def softmax(x):
    z=np.exp(x-x.max(-1,keepdims=True))
    return z/z.sum(-1,keepdims=True)
def flat(x):return x.reshape(-1,x.shape[-1])
def T(x):return x.swapaxes(-1,-2)
mom=[np.zeros_like(p) for p in params.values()]
var=[np.zeros_like(p) for p in params.values()]
step=0
def batch(ids,train):
    global step
    r=np.arange(N[ids].max())
    valid=r<N[ids,None]
    x=X[starts[ids,None]+r*valid]
    mask=np.where(valid,0,-1e5).astype('f')
    Q,K,V=x@q,x@k,x@v
    A=softmax((Q@T(K))*.5+mask[:,None,:])
    h=np.concatenate((x,A@V),axis=2)
    z=np.maximum(h@w,0)
    p=softmax((z@u)[:,:,0]+mask)
    y=Y[ids]
    if not train:return (p.argmax(1)==y).sum()
    p[np.arange(len(y)),y]-=1
    dl=p.reshape(-1,1)/len(y)
    dz=(dl@u.T)*(flat(z)>0)
    dc=(dz@w[64:].T).reshape(V.shape)
    da=dc@T(V)
    ds=.5*A*(da-(da*A).sum(-1,keepdims=True))
    xx=flat(x).T
    grads=[xx@flat(ds@K),xx@flat(T(ds)@Q),xx@flat(T(A)@dc),flat(h).T@dz,flat(z).T@dl]
    step+=1
    for param,m,s,g in zip(params.values(),mom,var,grads):
        m*=.9;m+=.1*g
        s*=.999;s+=.001*g*g
        param-=.002*np.sqrt(1-.999**step)/(1-.9**step)*m/(np.sqrt(s)+1e-7)

def groups(ids):
    order=ids[np.argsort(N[ids],kind='stable')]
    return np.array_split(order,max(1,len(order)//96))
best=0
for epoch in range(10):
    batches=groups(rng.permutation(cut))
    rng.shuffle(batches)
    for ids in batches:batch(ids,True)
    acc=sum(batch(ids,False) for ids in groups(np.arange(cut,len(Y))))/(len(Y)-cut)
    print(epoch+1,acc,flush=True)
    if acc>best:
        best=acc
        with open('firmware/src/weights.h','w') as out:
            for name,p in params.items():
                print('static const float '+name+'[]={'+','.join(f'{v:.9g}' for v in p.flat)+'};',file=out)
