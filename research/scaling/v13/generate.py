from pathlib import Path
s=Path('../v12/build.cpp').read_text()
for a,b in [('N=49*49*49*49','N=49*49*49*49*49'),('2401,117649}', '2401,117649,5764801}'),('array<int,4>','array<int,5>'),('k/117649}', 'k/117649%49,k/5764801}'),('!=45','!=44'),('l<4','l<5'),('r<4','r<5'),('vector<int>queue;queue.reserve(valid+parts.size());','vector<U>queue,front;'),('home+N*','home+U(N)*'),('for(size_t j=0;j<queue.size();j++){','size_t total=0;while(!queue.empty()){total+=queue.size();front.clear();for(size_t j=0;j<queue.size();j++){'),('int code=queue[j],k=code%N;','U code=queue[j];int k=code%N;'),('queue.push_back(target+N*x)','front.push_back(target+U(N)*x)'),('assert(queue.size()', 'queue.swap(front);}assert(total'),('i<count','i<count'),(':14;',':3;')]:s=s.replace(a,b)
s=s[:s.index('        // Six')]+'''        A shapes[]={{0,1,2,3,4},{0,1,2,7,8},{1,2,3,4,5}};
        A dest=shapes[i];
'''+s[s.index('        int home'):]
Path('five.cpp').write_text(s)
