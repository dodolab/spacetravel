uniform double holeTime;
uniform float cloudAmount;
uniform float flowDetail=1.;
uniform float diskLod=1.;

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
mat2 orbitVariation(vec2 state,mat2 variation){
    float k=3.*state.x-1.;
    return mat2(vec2(variation[0].y,k*variation[0].x),vec2(variation[1].y,k*variation[1].x));
}
void advanceRayBundle(vec2 state,mat2 variation,float h,out vec2 next,out mat2 nextVariation){
    // Variational equations share the primary RK4 stages. No screen derivatives
    // are evaluated inside divergent ray-marching control flow.
    vec2 a=slope(state),b=slope(state+a*h*.5);
    vec2 c=slope(state+b*h*.5),d=slope(state+c*h);
    mat2 da=orbitVariation(state,variation);
    mat2 db=orbitVariation(state+a*h*.5,variation+da*h*.5);
    mat2 dc=orbitVariation(state+b*h*.5,variation+db*h*.5);
    mat2 dd=orbitVariation(state+c*h,variation+dc*h);
    next=state+h*(a+2.*(b+c)+d)/6.;
    mat2 v=variation+h*(da+2.*(db+dc)+dd)/6.;
    nextVariation=mat2(clamp(v[0],vec2(-1e6),vec2(1e6)),clamp(v[1],vec2(-1e6),vec2(1e6)));
}
float diskFbm(vec3 p,float footprint,int octaves){
    float amplitude=.76,value=0.,width=max(0.,footprint*diskLod);
    for(int i=0;i<octaves;i++){
        float band=1.-smoothstep(.25,1.,width);
        if(band<=0.)break;
        value+=soft(p).r*(amplitude*band);
        p=rot*p*2.07+17.8;
        width*=2.07;amplitude*=.53;
    }
    return value;
}
float pixelWidth(vec3 dx,vec3 dy,vec3 shutter){
    return max(max(length(dx),length(dy)),length(shutter));
}
float diskRotationRate(float r){
    // One scale-free curve across the entire emitting disk. Constant logarithmic
    // shear avoids the narrow transition band of the previous inner boost.
    float q=4./r,q2=q*q;
    return 3.2*q2*q2;
}
float splineIntegral(float x){
    // CDF of the centered cubic B-spline, used to box-filter its radial rows.
    float u=-abs(x),a=max(0.,u+2.),b=max(0.,u+1.);
    a*=a;b*=b;
    float lower=(a*a-4.*b*b)/24.;
    return x<=0.?lower:1.-lower;
}
float resolvedDiskFlow(vec2 direction,float r,float delay,vec2 directionDx,vec2 directionDy,vec2 logRadius,
                       float radialFrequency,float angularFrequency,float seedOffset,int octaves){
    // Overlapping radial eddies retain their width during long sessions.
    // Blending their values (rather than indefinitely winding coordinates)
    // keeps trackable structures visible in magnified views of the gas.
    float radial=log(r/3.)*radialFrequency,cell=floor(radial);
    float footprint=(abs(logRadius.x)+abs(logRadius.y))*radialFrequency*diskLod;
    if(footprint>=6.)return 0.;
    float width=max(.05,footprint),visibility=1.-smoothstep(2.,6.,footprint);
    float flow=0.;
    for(int i=0;i<12;i++){
        float row=cell+float(i)-5.,delta=radial-row;
        float weight=max(0.,(splineIntegral(delta+width*.5)-splineIntegral(delta-width*.5))/width);
        if(weight<.00001)continue;
        float radius=3.*exp(row/radialFrequency);
        float rate=diskRotationRate(radius),omega=inversesqrt(2.*radius*radius*radius);
        float phase=float(mod(holeTime*double(rate)-double(delay*omega)*.15,6.283185307179586));
        vec2 p=spin(phase)*direction;
        float angular=pixelWidth(vec3(directionDx*angularFrequency,0.),vec3(directionDy*angularFrequency,0.),vec3(rate*angularFrequency/90.,0.,0.));
        flow+=weight*diskFbm(vec3(p*angularFrequency,row*9.73+seedOffset),angular,octaves);
    }
    return flow*visibility;
}
vec4 disk(vec3 ray,float r,float angularMomentum,float redshift,float delay,vec3 positionDx,vec3 positionDy){
    float inward=smoothstep(2.95,3.48,r);
    float boundary=inward*(1.-smoothstep(10.,18.,r));
    float omega=inversesqrt(2.*r*r*r);
    float factor=sqrt(1.-1.5/r)*redshift/(1.+angularMomentum*omega);
    vec2 direction=normalize(ray.xz);
    vec2 radiusGradient=vec2(dot(direction,positionDx.xz),dot(direction,positionDy.xz));
    vec2 logRadius=radiusGradient/r;
    vec2 directionDx=(positionDx.xz-direction*radiusGradient.x)/r;
    vec2 directionDy=(positionDy.xz-direction*radiusGradient.y)/r;
    float detailView=flowDetail*smoothstep(.20,.80,2.6/(length(eye)*frame.z));
    // All scales use stable, overlapping rows of the same advected field.
    // Filtering integrates that field; it never swaps to an unrelated texture
    // at an LOD boundary or winds radial coordinates indefinitely with time.
    float flow=resolvedDiskFlow(direction,r,delay,directionDx,directionDy,logRadius,14.,6.5,0.,3);
    float strands=resolvedDiskFlow(direction,r,delay,directionDx,directionDy,logRadius,80.,12.,17.5,3);
    float grain=resolvedDiskFlow(direction,r,delay,directionDx,directionDy,logRadius,180.,32.,41.7,3);
    float structure=exp(1.75*flow+.90*strands+.28*grain);
    float temp=6800.*pow(3.6/r,.73)*pow(max(.001,1.-sqrt(3./r))/.19,.25);
    float gTemp=temp*factor;
    float brightness=pow(gTemp/5600.,4.)*structure;
    // Reveal resolved flow as its projected size grows, without changing time
    // or orbital speed. Preserve the luminous wide view and the hottest veins.
    if(detailView>0.){
        float lanes=clamp(exp(4.5*flow-.65),.06,1.10);
        float contrast=detailView*smoothstep(.25,2.,brightness);
        brightness*=mix(1.,lanes,contrast)*mix(1.,.72,detailView);
    }
    // Ivory highlights and copper outer filaments retain detail in the bloom.
    vec3 color=thermal(max(1100.,gTemp))*vec3(1.,.96,.86);
    float opacity=boundary*(.78+.20*sat(structure));
    return vec4(color*brightness*1.35,opacity);
}
vec3 lensScene(vec3 d,vec3 rayDx,vec3 rayDy,out vec4 trace){
    trace=vec4(60000.,0.,0.,0.);
    float R=length(eye),u0=1./R;
    vec3 radial=eye*u0;
    float mu=dot(d,radial);
    vec3 lateral=d-mu*radial;
    float sint=max(1e-6,length(lateral));
    vec3 tangent=lateral/sint;
    float lapse=sqrt(1.-u0);
    float lambda=cross(radial,d).y*R/lapse;
    vec2 state=vec2(u0,-mu*u0*lapse/sint);
    vec2 muGradient=vec2(dot(rayDx,radial),dot(rayDy,radial));
    vec2 initialVariation=-u0*lapse*muGradient/(sint*sint*sint);
    mat2 variation=mat2(vec2(0.,clamp(initialVariation.x,-1e6,1e6)),vec2(0.,clamp(initialVariation.y,-1e6,1e6)));
    vec3 tangentDx=(rayDx-radial*muGradient.x)/sint+tangent*(mu*muGradient.x/(sint*sint));
    vec3 tangentDy=(rayDy-radial*muGradient.y)/sint+tangent*(mu*muGradient.y/(sint*sint));
    float stepAngle=quality==0?.113:quality==1?.066:.037;
    vec3 result=vec3(0.);
    float alpha=1.,phi=0.,delay=0.;
    float cloudPhase=float(mod(holeTime*.0008,6.283185307179586));
    vec3 cloudEvolution=.24*vec3(sin(cloudPhase),cos(cloudPhase),sin(2.*cloudPhase));
    vec3 p=radial;
    for(int i=0;i<420;i++){
        // Resolve plane crossings at large radius and near radial incidence.
        float h=min(stepAngle,.34*max(state.x,.045)/max(.001,abs(state.y)));
        vec2 next;mat2 nextVariation;
        advanceRayBundle(state,variation,h,next,nextVariation);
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
            float root=atan(-radial.y,tangent.y);
            float hitAngle=root+PI*ceil((phi-root)/PI);
            float f=clamp((hitAngle-phi)/h,0.,1.);
            hitAngle=phi+h*f;
            vec2 hitState;mat2 hitVariation;
            advanceRayBundle(state,variation,h*f,hitState,hitVariation);
            float u=hitState.x;
            if(u>1./18. && u<1./2.95){
                vec3 direction=cos(hitAngle)*radial+sin(hitAngle)*tangent;
                vec3 angleDirection=-sin(hitAngle)*radial+cos(hitAngle)*tangent;
                float denom=abs(angleDirection.y)<1e-6?(angleDirection.y<0.?-1e-6:1e-6):angleDirection.y;
                vec2 dAngle=-sin(hitAngle)*vec2(tangentDx.y,tangentDy.y)/denom;
                vec2 du=vec2(hitVariation[0].x,hitVariation[1].x)+hitState.y*dAngle;
                vec3 positionDx=(sin(hitAngle)*tangentDx+angleDirection*dAngle.x)/u-direction*(du.x/(u*u));
                vec3 positionDy=(sin(hitAngle)*tangentDy+angleDirection*dAngle.y)/u-direction*(du.y/(u*u));
                positionDx=clamp(positionDx,vec3(-1e6),vec3(1e6));
                positionDy=clamp(positionDy,vec3(-1e6),vec3(1e6));
                float ds=h*sqrt(1.+sq(state.y/state.x))/state.x,hitDelay=delay+f*ds;
                vec4 mat=disk(direction,1./u,lambda,1./lapse,hitDelay,positionDx,positionDy);
                if(mat.a>.08 && trace.x==60000.){
                    trace=vec4(hitDelay,1./u,clamp(-du/(u*u),vec2(-60000.),vec2(60000.)));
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
            trace.x=min(trace.x,delay);
            break;
        }
        if(phi>14.||alpha<.003)break;
        delay+=h*sqrt(1.+sq(state.y/state.x))/state.x;
        phi+=h;state=next;variation=nextVariation;p=q;
    }
    return result;
}
