// Estado mantido em memoria para testes com a ESP32.
// Reiniciar o servidor restaura estes valores iniciais.
module.exports = {
  usuarios: [
    { uid: "04 A3 2B 0E C7 2A 81", nome: "Felipe", ativo: true },
    { uid: "DE AD BE EF", nome: "Teste", ativo: true }
  ],

  vagas: [
    { id: 1, ocupada: false, uid_atual: null, entrada: null },
    { id: 2, ocupada: false, uid_atual: null, entrada: null }
  ]
};
