# Compares the words of two felix-hex files; the registers are ignored.
function load(which,   i,w){ sub(/;.*/,""); for(i=1;i<=NF;++i){ w=$i
 if(w ~ /^@/){at[which]=substr(w,2); a[which]=h(at[which])} else if(w ~ /^P=/) p[which]=h(substr(w,3)); else if(w !~ /=/){ if(a[which]>=64){ m[which,a[which]]=w; k[a[which]]=1; if (w !~ /^0+$/) last[which]=a[which]+4 } a[which]+=4 } } }
function h(s, i,v){v=0; for(i=1;i<=length(s);++i) v=v*16+index("0123456789ABCDEF",substr(s,i,1))-1; return v}
FNR==1{++f; at[f]=4096; a[f]=4096}
/; the segment table/{next}
{load(f)}
END{ for(x in k){ u=m[1,x]; v=m[2,x]; if(u=="")u="00000000"; if(v=="")v="00000000"; if(u!=v){ printf "%s: %05X hex %s asm %s\n", n, x, u, v; bad=1 } }
 if (p[1]!="" && p[1]!=p[2]) { printf "%s: start %X %X\n", n,p[1],p[2]; bad=1 } exit bad }
