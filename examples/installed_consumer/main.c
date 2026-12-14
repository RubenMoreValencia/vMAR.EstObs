#include <vmar_estobs/estobs.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    const double a[] = {1}, b[] = {1}, h[] = {1};
    const double q[] = {.1}, r[] = {.2}, x[] = {0}, p[] = {1};
    const double u[] = {1}, y[] = {1.5};
    double state[1], covariance[1], innovation[1], innovation_covariance[1], gain[1];
    vmar_estobs_discrete_model model = {1,1,1,a,b,h,q,r};
    vmar_estobs_prior prior = {x,p,u,y};
    vmar_estobs_result result = {state,covariance,innovation,innovation_covariance,gain};
    size_t wd=0, wi=0;
    if (vmar_estobs_workspace_required(1,1,1,&wd,&wi) != VMAR_ESTOBS_OK) return 1;
    double *workspace = calloc(wd,sizeof(double));
    size_t *indices = calloc(wi,sizeof(size_t));
    if (!workspace || !indices) { free(workspace); free(indices); return 2; }
    vmar_estobs_status status = vmar_estobs_kalman_discrete_step(
        &model,&prior,&result,workspace,wd,indices,wi);
    free(workspace); free(indices);
    if (status != VMAR_ESTOBS_OK || fabs(state[0]-1.4230769230769231)>2e-13 ||
        fabs(covariance[0]-.16923076923076924)>2e-13) {
        fprintf(stderr,"installed EstObs consumer FAIL: %s\n",vmar_estobs_status_string(status));
        return 3;
    }
    puts("installed EstObs consumer PASS; x=1.42307692308, P=0.169230769231");
    return 0;
}
