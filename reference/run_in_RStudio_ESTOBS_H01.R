cat("ESTOBS-H01 independent R oracle\n")

# Scalar linear discrete Kalman step, computed independently in base R.
A <- matrix(1,1,1); B <- matrix(1,1,1); H <- matrix(1,1,1)
Q <- matrix(.1,1,1); R <- matrix(.2,1,1)
x_prior <- 0; P_prior <- matrix(1,1,1); u <- 1; y <- 1.5
x_pred <- drop(A %*% x_prior + B %*% u)
P_pred <- A %*% P_prior %*% t(A) + Q
innovation <- drop(y - H %*% x_pred)
S <- H %*% P_pred %*% t(H) + R
K <- P_pred %*% t(H) %*% solve(S)
x_post <- drop(x_pred + K %*% innovation)
I <- diag(1)
P_post <- (I-K%*%H)%*%P_pred%*%t(I-K%*%H) + K%*%R%*%t(K)
stopifnot(abs(x_post-1.4230769230769231)<2e-12,
          abs(P_post[1,1]-0.16923076923076924)<2e-12,
          abs(innovation-.5)<2e-12, abs(S[1,1]-1.3)<2e-12,
          abs(K[1,1]-0.8461538461538461)<2e-12)

# Finite-horizon observability rank from independent base-R SVD.
rank_observability <- function(A,H,atol=0,rtol=1e-12) {
  nx <- nrow(A); O <- H
  block <- H
  if (nx>1) for (i in 2:nx) { block <- block %*% A; O <- rbind(O,block) }
  sigma <- svd(O,nu=0,nv=0)$d
  threshold <- max(atol,rtol*max(sigma))
  list(rank=sum(sigma>threshold),threshold=threshold,singular_values=sigma)
}
observable <- rank_observability(matrix(c(1,0,1,1),2,2),matrix(c(1,0),1,2))
unobservable <- rank_observability(diag(c(.9,.5)),matrix(c(1,0),1,2))
stopifnot(observable$rank==2, unobservable$rank==1)

cat(sprintf("Kalman: x=%.12g, P=%.12g, innovation=%.12g, S=%.12g\n",
            x_post,P_post[1,1],innovation,S[1,1]))
cat(sprintf("observability ranks: observable=%d, unobservable=%d\n",
            observable$rank,unobservable$rank))
cat("ESTOBS-H01 independent R oracle PASS\n")
