// Both volumes return emissivity per unit length and extinction, not premultiplied alpha.
vec4 galaxy(vec3 p){
    float r=length(p.xz),z=abs(p.y-warp(p.xz));
    float b=length(p*vec3(1.,1.48,1.));
    vec3 old=vec3(1.,.718,.457);
    vec3 core=old*(32.*exp(-b*19.)+240.*exp(-b*96.));
    if(morph==1)return vec4(old*exp(-b*5.4)*2.+core,0.);
    if(morph==2)core+=old*6.*exp(-length(p*vec3(6.,23.,18.)));
    float cutoff=1.-smoothstep(.88,1.45,r);
    if(z>.16 || cutoff<.001)return vec4(core,0.);
    vec3 q=p*vec3(6.,12.,6.);
    vec3 v=soft(q).xyz;
    float wisps=fractal(q*3.+v*.8,5);
    float phase=atan(p.z,p.x)-armAngle(r);
    float perturb=1.05*v.x+.5*wisps;
    float arm=phase*2.+perturb+.48*sin(3.*phase+4.*r);
    float waves=pow(.5+.5*cos(arm),4.);
    float split=pow(.5+.5*cos(phase*5.+3.*perturb),6.);
    float lane=pow(.5+.5*cos(arm-.68-.58*wisps),13.);
    vec3 detail=p*vec3(155.,35.,155.)+v*3.+wisps;
    float hatch=fractal(detail,5);
    float knots=exp(2.1*wisps+1.94*hatch);
    float weight=cutoff*exp(-r*2.7);
    float disk=weight*exp(-z*29.);
    float young=weight*exp(-z*59.);
    if(morph==3){
        waves=.65;lane=.38;weight*=exp(2.6*v.y);core*=.018;
        disk=weight*exp(-z*15.);young=disk;
    }
    float gas=young*(waves+.28*split)*(.16+knots);
    vec3 light=core+disk*old*1.94+vec3(.37,.61,1.)*(gas*9.+young*1.4);
    light+=vec3(1.,.038,.082)*gas*max(0.,knots-5.)*3.4;
    float dust=disk*(.085+lane*3.2+waves*.28)*exp(-.45*wisps+2.55*hatch);
    return vec4(light,dust*39.);
}

// Lower-frequency geometry is shared by the view ray and light visibility probes.
float clouds(vec3 p,out vec3 a,out vec3 curl){
    vec3 q=p*vec3(.87,.66,.91);
    curl=soft(q+1.7).xyz+.41*soft(q*2.13-3.).xyz;
    a=q+.36*curl;
    float sculpt=.32*cos(q.z*1.7)+.32*sin(q.x*1.9+q.y+curl.x)+curl.y*.39;
    float wall=-p.y-.36*p.x+sculpt-1.25;
    float spire=exp(-2.9*sq(p.x+.96-.23*p.y+.17*curl.x)-1.7*sq(p.z+.31))+
                exp(-3.8*sq(p.x-1.62+.32*p.y)-2.3*sq(p.z+3.9));
    return max(wall+1.62*spire,p.y+.28*p.x-2.13+sculpt);
}
float shadowProbe(vec3 p){
    vec3 a,curl;
    float wall=clouds(p,a,curl);
    return smoothstep(-.31,.24,wall+.68*soft(2.2*a).r);
}
vec4 nebula(vec3 p,vec3 dir){
    vec3 a,curl;
    float wall=clouds(p,a,curl);
    vec3 w=soft(a*3.).xyz+.35*soft(a*8.).xyz;
    float f=fractal(a*2.2+.27*w,5+quality);
    float filament=fractal(a*12.+w*.83+curl,4);
    float shape=wall+.86*f+.21*filament;
    float fog=exp(-.045*dot(p.xy,p.xy))*(1.-smoothstep(4.75,6.1,abs(p.z)));
    vec4 dist=vec4(len2(p-beacon[0]),len2(p-beacon[1]),len2(p-beacon[2]),len2(p-beacon[3]));
    float nearest=min(min(dist.x,dist.y),min(dist.z,dist.w));
    shape-=.64*exp(-nearest*1.36);
    float light=1./(.19+nearest);
    float veil=exp(-sq((shape+.13)*4.));
    float rim=exp(-abs(shape+.09)*17.);
    float body=smoothstep(-.08,.14,shape);
    float fold=exp(1.92*filament-.82*f);
    float dark=pow(sat(.27+soft(a*5.8+.5*w).y+.21*filament),4.);
    float dust=body*(7.2+fold*6.)+veil*.51*fold+dark*3.5;
    float ions=pow(max(0.,.43-f*.89+filament*.46),3.)*exp(-.49*abs(shape));
    vec3 blue=vec3(.066,.32,1.);
    vec3 copper=vec3(1.,.252,.06);
    // The host also powers this reflection cavity; blue scattering is stronger.
    vec3 ice=stellar==0?vec3(.45,.78,1.):thermal(hostTemperature())*vec3(.6,1.,1.9);
    vec3 sources=ice/(.18+dist.x)+vec3(1.,.44,.26)/(.24+dist.y)
                +blue/(.14+dist.z)+vec3(1.,.62,.41)/(.32+dist.w);
    vec4 weights=1./(.11+dist);
    weights*=weights;
    vec3 toLight=weights.x*(beacon[0]-p)+weights.y*(beacon[1]-p)
                +weights.z*(beacon[2]-p)+weights.w*(beacon[3]-p);
    toLight*=inversesqrt(.000001+len2(toLight));
    float visibility=1.;
    if(quality>0 && shape>-.85){
        float occ=shadowProbe(p+toLight*.24)+1.3*shadowProbe(p+toLight*.57);
        visibility=mix(1.,exp(-occ*1.65),smoothstep(-.85,-.46,shape));
    }
    float heating=(.044+light*.77+.66*smoothstep(-.35,.62,curl.z))*(.11+.89*visibility);
    vec3 emission=(copper*veil*.46+vec3(1.,.57,.28)*rim*1.56)*fold*heating;
    emission+=ions*(.047*blue+.046*sources)*(1.-body);
    float scattering=.84*pow(1.16-.8*dot(dir,toLight),-1.5);
    emission+=sources*(light*.006+.005*dust*exp(-2.8*body)*visibility*scattering);
    return vec4(1.28*emission,dust+.075*ions)*fog;
}
vec3 volume(vec3 d,out vec4 path,out float transmission){
    vec2 bounds=volumeRange(d);
    float start=bounds.x,span=bounds.y;
    vec3 total=vec3(0.);
    float T=1.;
    path=vec4(1.);
    int steps=quality==0?64:quality==1?144:288;
    if(scene==2) steps=max(40,int(steps*min(1.6,.52+.68*span)));
    float xi=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))+float(iteration)*.61803399);
    float ds=span/float(steps);
    if(span>0.) for(int i=0;i<steps;i++){
        vec3 p=eye+(start+ds*(float(i)+xi))*d;
        vec4 mat=scene==2?galaxy(p):nebula(p,d);
        float stepT=exp(-mat.w*ds);
        total+=T*mat.rgb*(mat.w>.0005?(1.-stepT)/mat.w:ds);
        T*=stepT;
        if(i+1==steps/4)path.x=T;
        if(i+1==steps/2)path.y=T;
        if(i+1==3*steps/4)path.z=T;
        if(T<.001){
            if(i+1<steps/4)path.x=T;
            if(i+1<steps/2)path.y=T;
            if(i+1<3*steps/4)path.z=T;
            break;
        }
    }
    path.w=T;
    transmission=T;
    if(scene==2)total*=mix(.39,.92,smoothstep(.01,.42,abs(eye.y)));
    return total+T*sky(d)*(scene==2?.065:.8);
}
