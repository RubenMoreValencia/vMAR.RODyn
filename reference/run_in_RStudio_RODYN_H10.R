exe <- Sys.getenv("RODYN_EIGHT_EXAMPLE", unset = "build-acceptance/release/rodyn_eight_families")
stopifnot(file.exists(exe))
lines <- system2(exe, stdout = TRUE, stderr = FALSE)
stopifnot(is.null(attr(lines, "status")) || attr(lines, "status") == 0L)
d <- read.csv(text = paste(lines, collapse = "\n"))
ref <- rbind(c(exp(-.1),4,0),c(2,2,10),c(0,9,3),
             c(10*exp(-.2),10*(1-exp(-.2)),0),c(1,1,2.5),
             c(2*(1-exp(-.1)),2*exp(-.2),1),c(0,.25,-1),c(5,3,.75))
stopifnot(identical(as.character(d$family),paste0("F",1:8)))
err <- max(abs(as.matrix(d[,c("metric1","metric2","metric3")])-ref))
stopifnot(is.finite(err),err<=5e-7)
cat(sprintf("RODyn eight-family R PASS: casos=8 error=%.3g\n",err))
