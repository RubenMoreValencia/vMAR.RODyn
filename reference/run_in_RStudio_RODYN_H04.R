exe <- Sys.getenv("RODYN_RESOURCES_EXAMPLE", unset = "build-acceptance/release/rodyn_resources_example")
stopifnot(file.exists(exe))
lines <- system2(exe, stdout = TRUE, stderr = FALSE)
stopifnot(is.null(attr(lines, "status")) || attr(lines, "status") == 0L)
d <- read.csv(text = paste(lines, collapse = "\n"))
viol <- pmax(0, -d$x1, -d$x2, d$x1+d$x2-d$b1, 2*d$x1+d$x2-d$b2)
gap <- d$b1+d$b2-d$objective
stopifnot(nrow(d)==320L, all(is.finite(as.matrix(d))), max(viol)<1e-8,
          max(abs(d$objective-3*d$x1-2*d$x2))<1e-8, min(gap)>-1e-8,
          abs(gap[160])<1e-5, abs(gap[320])<1e-5, d$jump_scale[161]<1)
cat(sprintf("RODyn H04 oraculo R PASS: filas=%d violacion=%.3g brecha_final=%.3g\n",
            nrow(d), max(viol), abs(gap[320])))
