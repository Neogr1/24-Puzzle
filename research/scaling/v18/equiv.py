from bench import *
sys.path.insert(0,'../v16')
from gen import base,save
if __name__=='__main__':
    save(base,'clean')
    subprocess.run(['g++','-std=c++20','-march=native','-O3','fixedclean.cpp','-o','/tmp/fixedC18'],check=True)
    run('final',3,'clean',[0],'/tmp/fixedC18')
    def paths(name):
        return {r['case']:r['path'] for r in csv.DictReader(open(name+'.csv'))if r['model']=='0'}
    assert paths('clean')==paths('matched')
    print('verified v15 paths',len(paths('clean')))
