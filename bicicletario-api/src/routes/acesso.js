const express = require("express");
const estado = require("../data/estado");

const router = express.Router();

// Normaliza UIDs para comparar ignorando caixa e espacos extras.
function normalizarUid(uid) {
  if (typeof uid !== "string") {
    return "";
  }

  return uid.trim().replace(/\s+/g, " ").toUpperCase();
}

function buscarUsuario(uid) {
  const uidNormalizado = normalizarUid(uid);
  return estado.usuarios.find((usuario) => normalizarUid(usuario.uid) === uidNormalizado);
}

function buscarVaga(id) {
  return estado.vagas.find((vaga) => vaga.id === Number(id));
}

router.post("/acesso", (req, res) => {
  const uid = normalizarUid(req.body.uid);
  const vaga = buscarVaga(req.body.vaga);
  const usuario = buscarUsuario(uid);

  if (!usuario) {
    return res.status(403).json({
      autorizado: false,
      mensagem: "Tag n\u00e3o cadastrada"
    });
  }

  if (!usuario.ativo) {
    return res.status(403).json({
      autorizado: false,
      mensagem: "Acesso bloqueado"
    });
  }

  if (!vaga) {
    return res.status(404).json({
      autorizado: false,
      mensagem: "Vaga n\u00e3o encontrada"
    });
  }

  if (vaga.ocupada && normalizarUid(vaga.uid_atual) === uid) {
    vaga.ocupada = false;
    vaga.uid_atual = null;
    vaga.entrada = null;

    return res.json({
      autorizado: true,
      mensagem: "Bicicleta retirada",
      usuario: usuario.nome
    });
  }

  if (vaga.ocupada && normalizarUid(vaga.uid_atual) !== uid) {
    return res.status(409).json({
      autorizado: false,
      mensagem: "Vaga ocupada por outro usu\u00e1rio"
    });
  }

  vaga.ocupada = true;
  vaga.uid_atual = uid;
  vaga.entrada = new Date().toISOString();

  return res.json({
    autorizado: true,
    mensagem: "Acesso liberado",
    usuario: usuario.nome
  });
});

router.post("/saida", (req, res) => {
  const uid = normalizarUid(req.body.uid);
  const vaga = buscarVaga(req.body.vaga);

  // A ESP32 ignora falhas aqui; por isso a rota sempre responde sucesso.
  if (vaga && vaga.ocupada && normalizarUid(vaga.uid_atual) === uid) {
    vaga.ocupada = false;
    vaga.uid_atual = null;
    vaga.entrada = null;
  }

  return res.json({ ok: true });
});

router.get("/vagas", (req, res) => {
  return res.json({
    vagas: estado.vagas.map((vaga) => ({
      id: vaga.id,
      ocupada: vaga.ocupada,
      uid_atual: vaga.uid_atual,
      entrada: vaga.entrada
    }))
  });
});

router.get("/usuarios", (req, res) => {
  return res.json({
    usuarios: estado.usuarios.map((usuario) => ({
      uid: usuario.uid,
      nome: usuario.nome,
      ativo: usuario.ativo
    }))
  });
});

module.exports = router;
