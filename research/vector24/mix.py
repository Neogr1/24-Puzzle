from prep import *
chosen=[10043,10184,20003,20022,20097,20134,20174,20256,40411,351,40200,40272,40297,20227,10283,40339]
def write():
    # Four direction schedules for each of fourteen ranking methods.
    with open('palette.cfg','w')as f:
        for score in [1,2,3,7,9,14,15,16,27,28,29,30,18,19]:
            for start,period in [(0,20),(0,0),(181,0),(-12,0)]:
                print(score,start,period,4096,0,181,4096,file=f)
    d=dev()
    with open('tough.in','w') as f:
        for i in chosen:print(i,d[i][1]+2,*d[i][0],file=f)
if __name__=='__main__':write()
