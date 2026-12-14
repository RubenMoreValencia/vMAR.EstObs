#include <vmar_estobs/estobs.h>
#include <vmar_numalg/status.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(name, condition) do { \
    if (!(condition)) { fprintf(stderr, "FAIL %s\n", name); ++failures; } \
    else { fprintf(stdout, "PASS %s\n", name); } \
} while (0)

static int near(double a, double b, double tol) {
    return fabs(a - b) <= tol * fmax(1.0, fmax(fabs(a), fabs(b)));
}

static vmar_estobs_status run_step(
    const vmar_estobs_discrete_model *m, const vmar_estobs_prior *p,
    vmar_estobs_result *r, double *w, size_t wd, size_t *iw, size_t wi) {
    return vmar_estobs_kalman_discrete_step(m, p, r, w, wd, iw, wi);
}

int main(void) {
    size_t wd = 0, wi = 0;
    CHECK("workspace query", vmar_estobs_workspace_required(1, 1, 1, &wd, &wi) == VMAR_ESTOBS_OK && wd > 0 && wi > 0);
    double workspace[4096];
    size_t indices[512];

    /* Scalar closed-form Kalman update. */
    const double a1[] = {1.0}, b1[] = {1.0}, h1[] = {1.0};
    const double q1[] = {0.1}, r1[] = {0.2}, x1[] = {0.0}, p1[] = {1.0};
    const double u1[] = {1.0}, y1[] = {1.5};
    double xo1[] = {-7}, po1[] = {-7}, innov1[] = {-7}, so1[] = {-7}, k1[] = {-7};
    vmar_estobs_discrete_model m1 = {1, 1, 1, a1, b1, h1, q1, r1};
    vmar_estobs_prior prior1 = {x1, p1, u1, y1};
    vmar_estobs_result out1 = {xo1, po1, innov1, so1, k1};
    CHECK("scalar update", run_step(&m1, &prior1, &out1, workspace, sizeof workspace / sizeof *workspace,
                                    indices, sizeof indices / sizeof *indices) == VMAR_ESTOBS_OK);
    CHECK("scalar state and innovation", near(xo1[0], 1.4230769230769231, 2e-14) && near(innov1[0], 0.5, 2e-14));
    CHECK("scalar covariance, gain and S", near(po1[0], 0.16923076923076924, 2e-14) &&
          near(k1[0], 0.8461538461538461, 2e-14) && near(so1[0], 1.3, 2e-14));

    /* Independent nx, nu and ny; one measured component of a 2-state model. */
    CHECK("workspace query mixed dimensions", vmar_estobs_workspace_required(2, 1, 1, &wd, &wi) == VMAR_ESTOBS_OK);
    const double a2[] = {1,0,0,1}, b2[] = {1,0}, h2[] = {1,0};
    const double q2[] = {0.1,0,0,0.2}, r2[] = {0.25}, x2[] = {0,2};
    const double p2[] = {1,0,0,4}, u2[] = {1}, y2[] = {1.5};
    double xo2[2] = {77,77}, po2[4] = {77,77,77,77}, innov2[1] = {77}, so2[1] = {77}, k2[2] = {77,77};
    vmar_estobs_discrete_model m2 = {2,1,1,a2,b2,h2,q2,r2};
    vmar_estobs_prior prior2 = {x2,p2,u2,y2};
    vmar_estobs_result out2 = {xo2,po2,innov2,so2,k2};
    CHECK("mixed-dimension update", run_step(&m2,&prior2,&out2,workspace,4096,indices,512) == VMAR_ESTOBS_OK);
    CHECK("mixed-dimension values", near(xo2[0],1.4074074074074074,2e-14) && near(xo2[1],2,2e-14) &&
          near(po2[0],0.20370370370370372,3e-14) && near(po2[3],4.2,3e-14) &&
          near(k2[0],0.8148148148148148,2e-14) && near(k2[1],0,2e-14));

    /* No control input is represented by nu=0 and NULL B/u. */
    CHECK("workspace query without input", vmar_estobs_workspace_required(1,0,1,&wd,&wi) == VMAR_ESTOBS_OK);
    vmar_estobs_discrete_model mn = {1,0,1,a1,NULL,h1,q1,r1};
    vmar_estobs_prior pn = {x1,p1,NULL,y1};
    double xn=77,pn_out=77,in=77,sn=77,kn=77;
    vmar_estobs_result rn = {&xn,&pn_out,&in,&sn,&kn};
    CHECK("zero-input update", run_step(&mn,&pn,&rn,workspace,4096,indices,512) == VMAR_ESTOBS_OK && near(xn,1.2692307692307692,2e-14));

    /* Two measured channels produce a non-diagonal innovation covariance. */
    const double ai[] = {1,0,0,1}, hi[] = {1,0,1,1};
    const double qi[] = {0,0,0,0}, ri[] = {1,0,0,1};
    const double xi[] = {0,0}, pi[] = {1,0,0,1}, yi[] = {1,2};
    vmar_estobs_discrete_model mi = {2,0,2,ai,NULL,hi,qi,ri};
    vmar_estobs_prior pri = {xi,pi,NULL,yi};
    double xoi[2], poi[4], invi[2], soi[4], ki[4];
    vmar_estobs_result oi = {xoi,poi,invi,soi,ki};
    CHECK("MIMO workspace query", vmar_estobs_workspace_required(2,0,2,&wd,&wi)==VMAR_ESTOBS_OK);
    CHECK("MIMO update and non-diagonal S", run_step(&mi,&pri,&oi,workspace,4096,indices,512)==VMAR_ESTOBS_OK &&
          near(xoi[0],.8,2e-14) && near(xoi[1],.6,2e-14) &&
          near(soi[0],2,2e-14) && near(soi[1],1,2e-14) &&
          near(soi[2],1,2e-14) && near(soi[3],3,2e-14) &&
          near(ki[0],.4,2e-14) && near(ki[1],.2,2e-14) &&
          near(ki[2],-.2,2e-14) && near(ki[3],.4,2e-14) &&
          near(poi[0],.4,2e-14) && near(poi[1],-.2,2e-14) &&
          near(poi[2],-.2,2e-14) && near(poi[3],.6,2e-14));

    /* More observation channels than state dimensions. */
    const double ah[] = {1}, hh[] = {1,1}, qh[] = {0}, rh[] = {1,0,0,1};
    const double xh[] = {0}, ph[] = {1}, yh[] = {1,1};
    vmar_estobs_discrete_model mh = {1,0,2,ah,NULL,hh,qh,rh};
    vmar_estobs_prior prh = {xh,ph,NULL,yh};
    double xoh[1], poh[1], invh[2], soh[4], kh[2];
    vmar_estobs_result oh = {xoh,poh,invh,soh,kh};
    CHECK("more observations workspace query", vmar_estobs_workspace_required(1,0,2,&wd,&wi)==VMAR_ESTOBS_OK);
    CHECK("more observations than states", run_step(&mh,&prh,&oh,workspace,4096,indices,512)==VMAR_ESTOBS_OK &&
          near(xoh[0],2.0/3.0,2e-14) && near(poh[0],1.0/3.0,2e-14) &&
          near(soh[0],2,2e-14) && near(soh[1],1,2e-14) &&
          near(soh[2],1,2e-14) && near(soh[3],2,2e-14));

    /* Failures preserve every output. */
    double sentinels[] = {77,77,77,77,77};
    vmar_estobs_result untouched = {&sentinels[0],&sentinels[1],&sentinels[2],&sentinels[3],&sentinels[4]};
    CHECK("short workspace is atomic", vmar_estobs_kalman_discrete_step(&m1,&prior1,&untouched,workspace,1,indices,512) == VMAR_ESTOBS_ERR_WORKSPACE &&
          sentinels[0]==77 && sentinels[1]==77 && sentinels[2]==77 && sentinels[3]==77 && sentinels[4]==77);
    double nonsym[] = {1,0.1,0,1};
    vmar_estobs_prior badp = {x2,nonsym,u2,y2};
    double sentinels2[10];
    for (size_t i=0;i<10;i++) sentinels2[i]=77;
    vmar_estobs_result untouched2 = {&sentinels2[0],&sentinels2[2],&sentinels2[6],&sentinels2[7],&sentinels2[8]};
    CHECK("asymmetric prior rejected atomically", vmar_estobs_kalman_discrete_step(&m2,&badp,&untouched2,workspace,4096,indices,512) == VMAR_ESTOBS_ERR_COVARIANCE &&
          sentinels2[0]==77 && sentinels2[1]==77 && sentinels2[2]==77 && sentinels2[3]==77 && sentinels2[4]==77 &&
          sentinels2[5]==77 && sentinels2[6]==77 && sentinels2[7]==77 && sentinels2[8]==77 && sentinels2[9]==77);
    const double bad_r[] = {-1.0};
    vmar_estobs_discrete_model badm = {1,1,1,a1,b1,h1,q1,bad_r};
    for (size_t i=0;i<5;i++) sentinels[i]=77;
    CHECK("non-positive R rejected atomically", vmar_estobs_kalman_discrete_step(&badm,&prior1,&untouched,workspace,4096,indices,512) == VMAR_ESTOBS_ERR_COVARIANCE &&
          sentinels[0]==77 && sentinels[1]==77 && sentinels[2]==77 && sentinels[3]==77 && sentinels[4]==77);
    const double nan_y[] = {NAN};
    vmar_estobs_prior badfinite = {x1,p1,u1,nan_y};
    for (size_t i=0;i<5;i++) sentinels[i]=77;
    CHECK("non-finite observation rejected atomically", vmar_estobs_kalman_discrete_step(&m1,&badfinite,&untouched,workspace,4096,indices,512) == VMAR_ESTOBS_ERR_NONFINITE &&
          sentinels[0]==77 && sentinels[1]==77 && sentinels[2]==77 && sentinels[3]==77 && sentinels[4]==77);
    vmar_estobs_result aliased = { (double *)x1, &sentinels[1], &sentinels[2], &sentinels[3], &sentinels[4] };
    CHECK("input/output alias rejected", vmar_estobs_kalman_discrete_step(&m1,&prior1,&aliased,workspace,4096,indices,512) == VMAR_ESTOBS_ERR_ALIAS);
    size_t same = 0;
    CHECK("workspace query rejects aliased outputs", vmar_estobs_workspace_required(1,1,1,&same,&same) == VMAR_ESTOBS_ERR_ALIAS);
    CHECK("status strings and map", strcmp(vmar_estobs_status_string(VMAR_ESTOBS_OK),"success")==0 &&
          vmar_estobs_error_map(VMAR_NA_ERR_NOT_POSDEF) == VMAR_ESTOBS_ERR_COVARIANCE);

    /* Finite-horizon observability rank via NumAlg's SVD and explicit tolerance. */
    size_t owd=0, owi=0, obs_rank=99;
    double obs_threshold=99, obs_sigma[2]={99,99};
    const double ao[] = {1,1,0,1}, ho[] = {1,0};
    CHECK("observability workspace query", vmar_estobs_observability_workspace_required(2,1,&owd,&owi)==VMAR_ESTOBS_OK && owd>0 && owi>0);
    CHECK("observable system rank", vmar_estobs_observability_rank(2,1,ao,ho,0,1e-12,1e-14,100,
          &obs_rank,&obs_threshold,obs_sigma,2,workspace,4096,indices,512)==VMAR_ESTOBS_OK &&
          obs_rank==2 && obs_sigma[0]>obs_sigma[1] && obs_sigma[1]>obs_threshold);
    const double au[] = {.9,0,0,.5};
    obs_rank=99; obs_threshold=99; obs_sigma[0]=obs_sigma[1]=99;
    CHECK("unobservable system rank", vmar_estobs_observability_rank(2,1,au,ho,0,1e-12,1e-14,100,
          &obs_rank,&obs_threshold,obs_sigma,2,workspace,4096,indices,512)==VMAR_ESTOBS_OK &&
          obs_rank==1 && obs_sigma[0]>obs_threshold && obs_sigma[1]<=obs_threshold);
    obs_rank=99; obs_threshold=99; obs_sigma[0]=obs_sigma[1]=99;
    CHECK("observability short workspace is atomic", vmar_estobs_observability_rank(2,1,ao,ho,0,1e-12,1e-14,100,
          &obs_rank,&obs_threshold,obs_sigma,2,workspace,1,indices,512)==VMAR_ESTOBS_ERR_WORKSPACE &&
          obs_rank==99 && obs_threshold==99 && obs_sigma[0]==99 && obs_sigma[1]==99);
    CHECK("observability invalid tolerance", vmar_estobs_observability_rank(2,1,ao,ho,0,1e-12,0,100,
          &obs_rank,&obs_threshold,obs_sigma,2,workspace,4096,indices,512)==VMAR_ESTOBS_ERR_ARGUMENT);

    if (failures) {
        fprintf(stderr, "%d EstObs contract checks failed\n", failures);
        return 1;
    }
    puts("ESTOBS-H01 contract PASS");
    return 0;
}
