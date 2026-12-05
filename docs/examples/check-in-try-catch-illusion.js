async function confirmarCheckIn(participanteId) {
    try {
        const credencial = await apiDevFest.gerarCracha(participanteId);
        await enviarEmailConfirmacao(credencial);

        return {
            status: "CONFIRMADO", credencial
        };
    } catch (erro) {
        console.error("Falha no check-in:", erro);
        throw new Error("Tente novamente mais tarde.");
    } finally {
        fecharConexao();
    }
}