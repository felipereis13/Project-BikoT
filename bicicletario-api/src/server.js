const express = require("express");
const fs = require("fs");
const path = require("path");
const crypto = require("crypto");
const acessoRoutes = require("./routes/acesso");

function carregarEnv(arquivo) {
  if (!fs.existsSync(arquivo)) {
    return;
  }

  const linhas = fs.readFileSync(arquivo, "utf8").split(/\r?\n/);

  for (const linha of linhas) {
    const texto = linha.trim();

    if (!texto || texto.startsWith("#") || !texto.includes("=")) {
      continue;
    }

    const indice = texto.indexOf("=");
    const chave = texto.slice(0, indice).trim();
    let valor = texto.slice(indice + 1).trim();

    if (
      valor.length >= 2 &&
      ((valor.startsWith('"') && valor.endsWith('"')) ||
        (valor.startsWith("'") && valor.endsWith("'")))
    ) {
      valor = valor.slice(1, -1);
    }

    if (!process.env[chave]) {
      process.env[chave] = valor;
    }
  }
}

function compararConstante(a, b) {
  const bufferA = Buffer.from(a || "");
  const bufferB = Buffer.from(b || "");

  if (bufferA.length !== bufferB.length) {
    return false;
  }

  return crypto.timingSafeEqual(bufferA, bufferB);
}

carregarEnv(path.resolve(__dirname, "../../.env"));
carregarEnv(path.resolve(__dirname, "../.env"));

const app = express();
const PORTA = Number(process.env.PORT || 3000);
const API_KEY = process.env.API_KEY;

if (!API_KEY) {
  throw new Error("API_KEY nao definida no .env");
}

app.use(express.json());

// Registra metodo, rota, body e status de cada resposta.
app.use((req, res, next) => {
  res.on("finish", () => {
    console.log(`${req.method} ${req.originalUrl}`, req.body, `status=${res.statusCode}`);
  });

  next();
});

app.use("/api", (req, res, next) => {
  const chaveRecebida = req.get("X-API-Key");

  if (!compararConstante(chaveRecebida, API_KEY)) {
    return res.status(401).json({ erro: "API key invalida" });
  }

  return next();
});

app.use("/api", acessoRoutes);

app.listen(PORTA, () => {
  console.log(`Biciclet\u00e1rio API rodando em http://localhost:${PORTA}`);
});
