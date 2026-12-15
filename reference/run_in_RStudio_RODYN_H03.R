# Oráculo analítico independiente. Ejecutar después de compilar rodyn_example.
# Defina RODYN_EXAMPLE si el ejecutable no está en build/rodyn_example.
exe <- Sys.getenv("RODYN_EXAMPLE", unset = "build/rodyn_example")
stopifnot(file.exists(exe))
lines <- system2(exe, c("0.05", "240"), stdout = TRUE, stderr = FALSE)
stopifnot(is.null(attr(lines, "status")) || attr(lines, "status") == 0L)
d <- read.csv(text = paste(lines, collapse = "\n"))
hit <- log(1.5)
a <- d$time <= hit
ref1 <- ifelse(a, 4 - 4*exp(-d$time), 2 - (2/3)*exp(-(d$time-hit)))
ref2 <- ifelse(a, 4 - 2*exp(-d$time), 2 + (2/3)*exp(-(d$time-hit)))
err <- max(abs(d$x1-ref1), abs(d$x2-ref2))
stopifnot(nrow(d) > 0, sum(d$event) == 1, err <= 2e-7,
          max(d$guard) <= 2e-11, abs(d$event_time[d$event == 1]-hit) <= 2e-7)
cat(sprintf("RODyn oraculo R PASS: filas=%d error=%.3g\n", nrow(d), err))
