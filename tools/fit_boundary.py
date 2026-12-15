"""Fit a regularized pairwise ranking cost. Split by source board, never by pair."""
import sys
import numpy as np
from scipy.optimize import minimize
from scipy.special import expit

data = np.loadtxt(sys.argv[1])
train = data[:, 0] <= 80
x = data[train, 1:]
test = data[~train, 1:]

def objective(w):
    z = x @ w
    return np.logaddexp(0, z).sum() + 5*(w @ w), x.T @ expit(z) + 10*w

fit = minimize(objective, np.zeros(x.shape[1]), jac=True, method="BFGS", tol=1e-5)
if not fit.success:
    raise RuntimeError(fit.message)
print("train/validation pairs", len(x), len(test))
for name, w in [("chain proxy", np.array([1,0,0,-.073033,-.106019,0])), ("policy", fit.x)]:
    score = test @ w
    print(name, w, "held-out preference", ((score < 0) + .5*(score == 0)).mean())
