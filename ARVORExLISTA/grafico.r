# 1. Define a pasta de trabalho exatamente onde o C salva o CSV (subpasta 'output')
setwd("C:/Users/olive/OneDrive/Desktop/Estrutura de Dados/projeto/arvorexlista/output")

# 2. Lê o arquivo CSV criado pelo C
dados <- read.csv("mediadecomparacoes.csv")

# 3. Abre a imagem PNG no mesmo diretório
png("grafico_comparacao.png", width = 900, height = 450)

# Configura 2 gráficos lado a lado
par(mfrow = c(1, 2))

# Gráfico 1: Linhas por sorteio
plot(dados$Sorteio, dados$Comp_Lista, type = "b", col = "firebrick", pch = 19, lwd = 2,
     ylim = c(0, max(dados$Comp_Lista) * 1.1),
     xlab = "Número do Sorteio", ylab = "Número de Comparações",
     main = "Comparações por Consulta")
lines(dados$Sorteio, dados$Comp_ABB, type = "b", col = "steelblue", pch = 17, lwd = 2)
grid()
legend("topright", legend = c("Lista Encadeada", "ABB"),
       col = c("firebrick", "steelblue"), pch = c(19, 17), lwd = 2, bty = "n")

# Gráfico 2: Média Geral
media_lista <- mean(dados$Comp_Lista)
media_abb <- mean(dados$Comp_ABB)
medias <- c(media_lista, media_abb)

bp <- barplot(medias, names.arg = c("Lista", "ABB"), col = c("firebrick", "steelblue"),
              ylab = "Média de Comparações", main = "Média de Esforço de Busca",
              ylim = c(0, max(medias) * 1.2))
text(x = bp, y = medias / 2, labels = round(medias, 1), col = "white", font = 2, cex = 1.2)

# Salva e encerra a gravação da imagem
dev.off()
