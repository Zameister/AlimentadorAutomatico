# AlimentadorAutomatico

# Alimentador Automático de Pets

## Descrição
Sistema embarcado desenvolvido com microcontrolador MSP430, projetado para dispensar alimentação automatizada para pets. O projeto surgiu da necessidade de fornecer uma solução tecnológica para alimentação controlada, utilizando princípios de sistemas digitais e programação em baixo nível.

## Arquitetura de Hardware
- **Microcontrolador**: MSP430G2553
- **Componentes Principais**:
  - Motor de passo para dispensação precisa
  - Módulo RTC (Real-Time Clock) para agendamento
  - Sensor de peso para verificação de porção
  - Interface de comunicação I2C

## Características Técnicas
- Linguagem de Programação: C
- Ambiente de Desenvolvimento: Code Composer Studio
- Comunicação: Protocolo I2C para sincronização de módulos
- Alimentação: Adaptador de energia + bateria backup

## Funcionalidades
- Programação de múltiplos horários de alimentação
- Controle preciso de quantidade de ração
- Registro de histórico de alimentações
- Possibilidade de acionamento manual e remoto
