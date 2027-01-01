"""Train drop-in FastEdge tables. Split by source board, not by trajectory."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'neighbors'))
from fit_edges import encode, read, write, N, fit
import numpy as np
from scipy import optimize, sparse
from scipy.special import expit

SPLIT = 270*800
QUANT = 4096


def features(rows, second):
    # The shared encoder returns features(second) - features(expert).
    batches = []
    for chunk in np.array_split(rows, 48):
        pairs = chunk[:, [1, second], :].reshape(-1, 28)
        batches.append(encode(pairs))
    return sparse.vstack(batches, format='csr')


def train(X, U, k, prior, strength):
    # X: diversion minus witness. U: origin minus witness.
    # A length-k walk in a reversible graph implies |d(alt)-d(origin)| <= k.
    # The witness drop k is a soft target: a recorded solution may be suboptimal.
    reg = np.full(N, 500.)
    reg[:2] = 5
    reg[2:2+fit.npatterns] = 120
    reg[2+fit.npatterns:fit.n] = 400
    scale = 1/np.sqrt(reg + np.asarray(X.power(2).sum(axis=0)).ravel())
    temp = 2.5
    def loss(v):
        w = prior + v*scale
        y = X @ w
        value = np.logaddexp(0., -temp*y).sum()
        dy = -temp*expit(-temp*y)
        if strength:
            u = U @ w
            diff = u-k
            alt = y-u
            excess = alt-np.clip(alt, -k, k)
            rate = strength/k
            value += .5*np.dot(rate, diff**2 + excess**2)
            dy += rate*excess
            grad = U.T @ (rate*(diff-excess))
        else:
            grad = 0.
        offset = w-prior
        value += .5*np.dot(offset, reg*offset)
        grad = grad + X.T @ dy + reg*offset
        return value, grad*scale
    result = optimize.minimize(loss, np.zeros(N), jac=True, method='L-BFGS-B',
                               options=dict(maxiter=100, ftol=1e-9))
    print('strength', strength, result.nit, result.message, flush=True)
    if not np.isfinite(result.fun):
        raise ValueError('invalid loss')
    return prior+result.x*scale


def main(path, folder):
    folder = Path(folder)
    folder.mkdir(parents=True, exist_ok=True)
    raw = np.fromfile(path, dtype='u1').reshape(300*800, 86)
    rows = raw[:, :84].reshape(-1, 3, 28)
    k = raw[:, 84].astype(float)
    assert np.all(k[::2]==1) and np.all((k[1::2]>=4)&(k[1::2]<=18))
    assert np.all(raw[:,85]>=k+8)
    X = features(rows, 2)
    U = features(rows, 0)
    print('design', X.shape, X.nnz, U.nnz, flush=True)
    x, u, steps = X[:SPLIT], U[:SPLIT], k[:SPLIT]
    hard = read('research/neighbors/edges.txt')
    easy = read('research/neighbors/easy.txt')
    def calibrate(q):
        change = u @ q
        return q*(change @ steps)/(change @ change)
    prior = calibrate(hard+easy)
    def evaluate(name, w):
        scores = X[SPLIT:] @ w
        delta = U[SPLIT:] @ w
        correct = (scores>0) + .5*(scores==0)
        print(name, 'local', correct[::2].mean(), 'detour', correct[1::2].mean(),
              'drop MAE', np.mean(np.abs(delta-k[SPLIT:])), flush=True)
    evaluate('base', prior)
    evaluate('hard3', calibrate(3*hard+easy))
    for name, strength in [('pair',0.), ('trace',.6), ('strong',3.)]:
        w = train(x, u, steps, prior, strength)
        q = np.rint(w*QUANT).astype(int)
        if np.abs(q).max()>32767:
            raise ValueError('signed 16-bit table overflow')
        target = folder/(name+'.txt')
        write(q,target)
        assert np.array_equal(read(target),q)
        evaluate(name, calibrate(q))


if __name__ == '__main__':
    main(*sys.argv[1:])
