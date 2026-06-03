const express = require("express");
const acessoRoutes = require("./routes/acesso");

const app = express();
const PORTA = 3000;

app.use(express.json());

// Registra metodo, rota, body e status de cada resposta.
app.use((req, res, next) => {
  res.on("finish", () => {
    console.log(`${req.method} ${req.originalUrl}`, req.body, `status=${res.statusCode}`);
  });

  next();
});

app.use("/api", acessoRoutes);

app.listen(PORTA, () => {
  console.log(`Biciclet\u00e1rio API rodando em http://localhost:${PORTA}`);
});
