
exe <- if (.Platform$OS.type == "windows") "abbxlista.exe" else "./abbxlista"
system("gcc abbxlista.c -o abbxlista")
system(exe)
dados <- read.csv("resultados.csv")
print(dados)
plotar <- function() {
  par(mfrow = c(1, 2))
  matplot(
    dados$n,
    dados[, c("comps_lista", "comps_abb")],
    type = "b",
    pch = 16:17,
    lty = 1,
    col = c("red", "blue"),
    xlab = "Número de dados (n)",
    ylab = "Média de comparações",
    main = "Lista vs ABB"
  )
  legend("topleft",
         legend = c("Lista", "ABB"),
         col = c("red", "blue"),
         pch = 16:17,
         lty = 1)
  matplot(
    dados$n,
    dados[, c("comps_lista", "comps_abb")],
    type = "b",
    pch = 16:17,
    lty = 1,
    col = c("red", "blue"),


    
    log = "y",

    xlab = "Número de dados (n)",
    ylab = "Média de comparações (escala log)",
    main = "Escala logarítmica"
  )

  legend("topleft",
         legend = c("Lista", "ABB"),
         col = c("red", "blue"),
         pch = 16:17,
         lty = 1)
}

plotar()
png("grafico.png", width = 1000, height = 450)
plotar()
dev.off()
