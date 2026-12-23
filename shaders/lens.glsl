uniform double holeTime;
uniform float cloudAmount;

// Large, slowly evolving clouds outside the luminous inner disk. Values are
// source radiance and extinction per Schwarzschild radius, not sprite alpha.
vec4 holeCloud(vec3 p,vec3 evolution){
    float r=length(p.xz);
    float shell=smoothstep(20.,32.,r)*(1.-smoothstep(78.,105.,r));
    float y=p.y-3.*sin(p.z*.035)-2.*sin(p.x*.055);
    shell*=exp(-sq(y/12.));
    if(shell<.003)return vec4(0.);
    vec3 q=p*vec3(.065,.10,.065);
    vec3 curl=soft(q*1.4+vec3(4.,9.,-2.)).xyz;
    float broad=fractal(q+1.6*curl+evolution,4);
    float wisps=fractal(q*4.4+curl+evolution,4);
    float density=max(0.,broad+.42*wisps+.065);
    float extinction=density*density*.095*shell*cloudAmount;
    if(extinction<.00001)return vec4(0.);
    // A coarse probe toward the disk darkens dense interiors, leaving warmer
    // illuminated folds among cooler, translucent outer wisps.
    float probe=fractal(q+1.6*curl+evolution+normalize(-p)*.45,3);
    float shadow=exp(-4.*max(0.,probe+.18));
    float heating=170./(r*r+250.);
    vec3 source=vec3(.012,.050,.070)+vec3(1.,.36,.08)*heating*shadow;
    source*=.70+.40*sat(.5-broad-.4*wisps);
    return vec4(source,extinction);
}
void integrateHoleCloud(vec3 a,vec3 b,vec3 evolution,inout vec3 light,inout float transmission){
    vec3 delta=b-a;
    float distance=length(delta);
    if(distance<.0001)return;
    vec3 direction=delta/distance;
    vec2 hit=sphere(a,direction,106.);
    float start=max(0.,hit.x),finish=min(distance,hit.y);
    if(finish<=start)return;
    float span=finish-start;
    int count=int(clamp(ceil(span/(quality==0?6.:4.)),1.,quality==0?3.:6.));
    float stepLength=span/float(count);
    float offset=iteration==0?.5:fract(.5+float(iteration)*.618033989);
    for(int i=0;i<6;i++){
        if(i>=count)break;
        vec3 p=a+direction*(start+(float(i)+offset)*stepLength);
        vec4 cloud=holeCloud(p,evolution);
        float opacity=1.-exp(-cloud.a*stepLength);
        light+=transmission*opacity*cloud.rgb;
        transmission*=1.-opacity;
    }
}
// Schwarzschild radius = 1. The orbit lies in the plane of the ray and the origin.
vec2 slope(vec2 state){return vec2(state.y,state.x*(1.5*state.x-1.));}
vec2 advanceOrbit(vec2 u,float stepAngle){
    vec2 a=slope(u),b=slope(u+a*stepAngle*.5);
    vec2 c=slope(u+b*stepAngle*.5),d=slope(u+c*stepAngle);
    return u+stepAngle*(a+2.*(b+c)+d)/6.;
}
float innerDiskWeight(float r){return 1.-smoothstep(3.5,6.5,r);}
float diskRotationRate(float r){
    // Accelerate the body of the innermost gas, including its large knots.
    // The local boost vanishes smoothly by 6.5 Rs, leaving the outer disk slow.
    return inversesqrt(2.*r*r*r)*mix(.42,42.,innerDiskWeight(r));
}
vec2 diskFilaments(vec2 direction,float x,float broad){
    float strands=fractal(vec3(direction*14.,x*110.+broad*3.),5);
    float grain=fractal(vec3(direction*46.,x*260.+broad*4.+strands),4);
    return vec2(strands,grain);
}
vec4 disk(vec3 ray,float r,float angularMomentum,float redshift,float delay){
    float inward=smoothstep(2.95,3.48,r);
    float boundary=inward*(1.-smoothstep(10.,18.,r));
    float omega=inversesqrt(2.*r*r*r);
    float factor=sqrt(1.-1.5/r)*redshift/(1.+angularMomentum*omega);
    // Reduce phases in double precision before converting to float: motion stays
    // smooth during long sessions, without resetting the sheared disk each lap.
    float inner=innerDiskWeight(r),rate=diskRotationRate(r);
    float orbit=float(mod(holeTime*double(rate)-double(delay*omega)*.15,6.283185307179586));
    float stream=float(mod(holeTime*double(omega*1.8*inner),6.283185307179586));
    float evolution=float(mod(holeTime*.0008,6.283185307179586));
    vec2 a=spin(orbit)*normalize(ray.xz);
    vec2 fast=spin(stream)*a;
    float x=log(r);
    vec3 q=vec3(a*4.,x*17.);
    vec3 evolving=.8*vec3(sin(evolution),cos(evolution),sin(2.*evolution));
    float broad=fractal(q+evolving,5);
    vec2 detail=diskFilaments(fast,x,broad);
    if(inner>.001){
        // A short shutter softens the fastest fine texture into flowing
        // strands, while the larger rotating knots remain easy to follow.
        float shutter=(rate+omega*1.8*inner)/180.;
        detail=.5*detail+.25*(diskFilaments(spin(-shutter)*fast,x,broad)+
                               diskFilaments(spin(shutter)*fast,x,broad));
    }
    float strands=detail.x,grain=detail.y;
    // Knots and filaments share the rapid inner orbit; the outer structures
    // retain their slow, coherent motion.
    float knots=fractal(vec3(a*8.,x*29.+broad*1.6)+evolving*.4,3);
    float structure=exp(1.10*broad+.90*strands+.28*grain+.65*knots);
    float temp=6800.*pow(3.6/r,.73)*pow(max(.001,1.-sqrt(3./r))/.19,.25);
    float gTemp=temp*factor;
    float brightness=pow(gTemp/5600.,4.)*structure;
    // Ivory highlights and copper outer filaments retain detail in the bloom.
    vec3 color=thermal(max(1100.,gTemp))*vec3(1.,.96,.86);
    float opacity=boundary*(.78+.20*sat(structure));
    return vec4(color*brightness*1.35,opacity);
}
vec3 lensScene(vec3 d,out float foregroundDepth){
    foregroundDepth=60000.;
    float R=length(eye),u0=1./R;
    vec3 radial=eye*u0;
    float mu=dot(d,radial);
    vec3 lateral=d-mu*radial;
    float sint=max(1e-6,length(lateral));
    vec3 tangent=lateral/sint;
    float lapse=sqrt(1.-u0);
    float lambda=cross(radial,d).y*R/lapse;
    vec2 state=vec2(u0,-mu*u0*lapse/sint);
    float stepAngle=quality==0?.113:quality==1?.066:.037;
    vec3 result=vec3(0.);
    float alpha=1.,phi=0.,delay=0.;
    float cloudPhase=float(mod(holeTime*.0008,6.283185307179586));
    vec3 cloudEvolution=.24*vec3(sin(cloudPhase),cos(cloudPhase),sin(2.*cloudPhase));
    vec3 p=radial;
    for(int i=0;i<420;i++){
        // Resolve plane crossings at large radius and near radial incidence.
        float h=min(stepAngle,.34*max(state.x,.045)/max(.001,abs(state.y)));
        vec2 next=advanceOrbit(state,h);
        vec3 q=cos(phi+h)*radial+sin(phi+h)*tangent;
        if(cloudAmount>0. && min(state.x,next.x)<1./20. && max(state.x,next.x)>1./110.){
            // Integrate along the traced curved path, so disk/horizon capture
            // and the lensed far side retain the correct compositing order.
            float endU=max(next.x,1./110.);
            float fraction=next.x>=1./110.?1.:clamp((state.x-endU)/max(1e-8,state.x-next.x),0.,1.);
            float angle=phi+h*fraction;
            vec3 end=(cos(angle)*radial+sin(angle)*tangent)/endU;
            integrateHoleCloud(p/state.x,end,cloudEvolution,result,alpha);
        }
        if((p.y>=0.)!=(q.y>=0.)){
            float f=p.y/(p.y-q.y);
            float u=advanceOrbit(state,h*f).x;
            if(u>1./18. && u<1./2.95){
                vec4 mat=disk(mix(p,q,f),1./u,lambda,1./lapse,delay);
                if(mat.a>.08 && foregroundDepth==60000.){
                    float ds=h*sqrt(1.+sq(state.y/state.x))/state.x;
                    foregroundDepth=delay+f*ds;
                }
                result+=alpha*mat.a*mat.rgb;
                alpha*=1.-mat.a;
            }
        }
        if(next.x<=0.){
            float exitAngle=phi+h*state.x/(state.x-next.x);
            vec3 background=cos(exitAngle)*radial+sin(exitAngle)*tangent;
            result+=alpha*sky(background)*vec3(.26,.55,.60);
            break;
        }
        if(next.x>=1.){
            foregroundDepth=min(foregroundDepth,delay);
            break;
        }
        if(phi>14.||alpha<.003)break;
        delay+=h*sqrt(1.+sq(state.y/state.x))/state.x;
        phi+=h;state=next;p=q;
    }
    return result;
}
