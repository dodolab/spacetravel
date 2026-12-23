float granules(vec3 p,float t){
    vec3 f=fract(p);
    float a=10.,b=10.;
    for(int x=-1;x<=1;x++) for(int y=-1;y<=1;y++) for(int z=-1;z<=1;z++){
        vec3 cell=vec3(x,y,z);
        vec3 h=rand3(floor(p)+cell);
        vec3 delta=cell+.5+.32*sin(6.28*h+t*(.45+.61*h.y))-f;
        float q=len2(delta);
        b=min(b,max(a,q));a=min(a,q);
    }
    return smoothstep(.005,.15,b-a)*(.72+.28*exp(-2.*a));
}
vec3 surface(vec3 p,float mu,float t,vec3 tint){
    vec3 n=p;
    vec3 q=n*9.;
    vec3 v=soft(q+vec3(0.,0.,t*.045)).xyz;
    float f=fractal(q+.48*v,6);
    vec3 w=n+.009*v+.002*soft(n*80.+v+t*.16).xyz;
    float footprint=2.*frame.z*max(.02,length(solarEye)-1.)/frame.y;
    float detail=1.-smoothstep(.001,.005,footprint/(mu+.2));
    float cellsPerRadius=stellar==1?236.:stellar==2?640.:412.;
    float gran=mix(.55,granules(w*cellsPerRadius,t),detail);
    float fine=fractal(n*485.+t*.38,4)*detail;
    float cells=fractal(w*75.+t*.12,5);
    float zone=soft(q*.67+2.).x+.22*f+.13*cells+.085*soft(w*45.).x;
    float spots=smoothstep(.71,.88,zone);
    float penumbra=1.-.7*spots-.27*smoothstep(.86,.94,zone);
    float hot=smoothstep(.31,.78,zone)*(.65+.35*sin(.7*t+2.*v.x));
    float lace=fractal(vec3(w.x*145.,w.y*275.,w.z*63.)+v*4.+cells+t*.16,5);
    float network=exp(-abs(f+.13*lace)*15.);
    float energy=exp(.56*f+.39*cells+.28*fine+.94*(gran-.5));
    energy+=network*.33+hot*(.7+3.*pow(max(0.,lace+.36),3.));
    energy*=penumbra*(.29+.71*pow(mu,.62));
    vec3 base=mix(tint*vec3(.96,.48,.3),tint,smoothstep(.18,1.4,energy));
    return base*energy*.61+vec3(1.,.36,.055)*exp(-mu*44.);
}
// Nested magnetic arches in local tangent frames, integrated through the shell.
float arches(vec3 p,vec3 pole,float size,float t,vec3 warpField){
    vec3 x=normalize(cross(pole,vec3(.3,0.,1.)));
    vec3 q=p-pole;
    vec3 a=vec3(dot(q,x),dot(q,pole),dot(q,cross(x,pole)))/size;
    a.x+=(pole.x+.66)*a.y+.27*a.y*a.y;
    a.z+=.24*a.x+.15*a.y;
    a+=warpField*.115;
    float r=length(a.xy*vec2(1.,.85));
    float power=exp(-sq((r-.77)*3.7)-sq(a.z*6.))*(.7+.58*sin(a.x*3.+t*.3));
    float hair=soft(vec3(r*22.,a.z*16.,.12*t+sin(3.*a.x+t*.3))).r;
    return power*exp(3.3*hair)*(.5+.5*sq(sin(t*.63+size*33.)));
}
vec3 solarRadiance(vec3 d,out bool occulted){
    // Parameterize the ray about closest approach to avoid subtracting large squared distances.
    vec3 closest=cross(d,cross(solarEye,d));
    float start=dot(solarEye,d),b=length(closest);
    occulted=start<0. && b<1.;
    if(b>=1.42)return vec3(0.);
    float shellHalf=sqrt(1.42*1.42-b*b);
    if(start>=shellHalf)return vec3(0.);
    float nearT=max(start,-shellHalf),farT=occulted?-sqrt(max(0.,1.-b*b)):shellHalf;
    float t=clockTime*(lightFlight!=0?.006:.3);
    mat2 turn=spin(t*.011);
    vec3 tint=thermal(hostTemperature());
    if(stellar==0)tint*=vec3(1.,.62,.26);
    float activity=stellar==1?1.7:stellar==2?.57:1.;
    vec3 c=vec3(0.);
    if(occulted){
        vec3 n=normalize(closest+farT*d);
        float mu=sat(-dot(n,d));
        n.xz=turn*n.xz;
        c=surface(n,mu,t,tint);
    }
    int steps=(quality==0?28:quality==1?64:112);
    if(occulted&&b<.955)steps/=2;
    float ds=(farT-nearT)/float(steps);
    float offset=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))+.618*iteration);
    float corona=0.;
    for(int i=0;i<steps;i++){
        vec3 p=closest+d*(nearT+(i+offset)*ds);
        p.xz=turn*p.xz;
        float h=length(p)-1.;
        vec3 n=normalize(p);
        vec3 turb=soft(p*27.-n*t*.32).xyz+.34*soft(p*91.+t*.37).xyz;
        float rays=soft(n*45.+turb*1.35).r+.49*soft(n*122.+turb*1.5).b;
        float a=arches(p,normalize(vec3(-.25,.88,.37)),.185,t,turb);
        a+=arches(p,normalize(vec3(.37,.79,.45)),.066,t,turb);
        a+=arches(p,normalize(vec3(.82,.4,.35)),.125,t,turb);
        a+=arches(p,normalize(vec3(-.83,-.48,-.24)),.14,t,turb);
        corona+=ds*(a*5.7+exp(rays*2.8)*(2.2*exp(-h*84.)+.052*exp(-h*11.)));
    }
    vec3 flame=mix(tint,vec3(1.,.16,.021),stellar==2?0.:.72);
    float exposureAdjustedFlux=stellar==1?.64:stellar==2?1.42:1.;
    return exposureAdjustedFlux*(c+flame*corona*activity*(occulted?.48:1.));
}
