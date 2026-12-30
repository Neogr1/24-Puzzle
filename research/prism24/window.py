"""Make Early 33's non-uniform endgame passes available as individually schedulable trials."""
from pathlib import Path
q=Path('experiment/research/relay')
s=(q/'engine.cpp').read_text()
marker='    if(t.method==37){'
assert s.count(marker)==1
s=s.replace(marker,'''    if(t.method>=40&&t.method<=56){
        // This matches step(Pass,cutoff,ratio) in the original early schedule.
        int m=t.method-40;
        moving::TwoEnds neutral{*atlas,edge_models[1],0,0},both{*atlas,edge_models[0],4,4};
        moving::LocalWindow window{{{edge_models[m==13?0:(m==14||m==16)?2:1],
            m==12?3:m==14?2:1,m==16?10800:m==12||m==15?1400:3200},t.cut,t.tail}};
        return m>=11?search(&window):m==9?search(&neutral):m==10?search(&both):m<3?search(&edge_models[m]):
              m<6?search(m==3?&combined:m==4?&challenger:&ranker):
              search(m==6?&second_score:m==7?&smooth1:&smooth3);
    }
'''+marker)
(q/'windowed.cpp').write_text(s)
