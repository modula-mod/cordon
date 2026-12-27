src=open('c100_arms34.cpp').read()
for tag in ['Arm3a-NoPrior-CE-Tern','Arm3b-Prior-CE-Tern']:
    key = '{"' + tag
    i=src.index(key)
    i=src.rindex('run_arm34', 0, i)
    j=src.index(';', i)+1
    src=src[:i]+'/* skipped: artifact exists */'+src[j:]
open('c100_arm4only.cpp','w').write(src)
