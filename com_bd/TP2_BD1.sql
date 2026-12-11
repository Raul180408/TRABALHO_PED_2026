create database if not exists streaming_2;
use streaming_2;

create table usuario (
    cpf char(11) primary key,
    nome varchar(100) not null,
    data_nascimento date not null,
    telefone varchar(20),
    email varchar(100) not null unique
    -- em vez de colocar o id da assinatura ativa aqui, tive que criar 
    -- o relacionamento 'ativa' em uma tabela separada, pois se não, ficaria
    -- as tabelas usuario e assinatura uma dependendo da outra
);

create table plano (
    id_plano int auto_increment primary key,
    nome varchar(50)not null,
    descricao varchar(255),
    valor_mensal float not null,
    qtd_max_perfis int not null,
    qualidade_max_reproducao varchar(20) not null
);

create table genero (
    id_genero int auto_increment primary key,
    nome varchar(50) not null unique,
    descricao varchar(255)
);

create table conteudo (
    id_conteudo int auto_increment primary key,
    titulo varchar(150) not null,
    descricao varchar(500),
    ano_lancamento int not null,
    duracao_minutos int not null,
    classificacao_indicativa varchar(10) not null,
    tipo_conteudo varchar(50)  not null,
    situacao enum('ativo', 'inativo') not null
);

-- Relacionamento N:N Conteúdo x Gênero
create table conteudo_genero (
    id_conteudo int not null,
    id_genero int not null,
    primary key (id_conteudo, id_genero),
    foreign key (id_conteudo) references conteudo(id_conteudo),
    foreign key (id_genero) references genero(id_genero)
);

-- Assinatura: entidade associativa Usuário x Plano, com ID próprio para o histórico
create table assinatura (
    id_assinatura int auto_increment primary key,
    cpf_usuario CHAR(11) not null,
    id_plano int not null,
    data_inicio date not null,
    data_prevista_termino date,
    situacao enum('ativa', 'pendente', 'encerrada') not null,
    unique (id_assinatura, cpf_usuario), -- o unique existe para a fk composta de assinatura_ativa conseguir referenciar e garantir que a assinatura pertence ao mesmo usuário
    foreign key (cpf_usuario) references usuario(cpf),
    foreign key (id_plano) references plano(id_plano)
);


create table assinatura_ativa (
    cpf_usuario CHAR(11) primary key,
    id_assinatura int not null unique,
    foreign key (id_assinatura, cpf_usuario) -- fk composta pra garantir que a assinatura tem que pertencer ao mesmo usuário
        references assinatura(id_assinatura, cpf_usuario)
    
);

create table perfil (
    id_perfil int auto_increment primary key,
    cpf_usuario CHAR(11) not null,
    nome varchar(50) not null,
    data_criacao date not null,
    tipo enum('infantil', 'adulto') not null default 'adulto',
    foreign key (cpf_usuario) references usuario(cpf)
);

-- 'Visualiza' entidade associativa Perfil x Conteúdo, com ID próprio para o histórico
create table visualiza (
    id_visualizacao int auto_increment primary key,
    id_perfil int not null,
    id_conteudo int not null,
    data_hora_inicio datetime not null,
    data_hora_termino datetime,
    percentual_assistido int CHECK (percentual_assistido BETWEEN 0 AND 100),
    CHECK (data_hora_termino IS NULL OR data_hora_termino >= data_hora_inicio),
    -- Evita registrar duas vezes a mesma visualização (mesmo instante de início)
    unique (id_perfil, id_conteudo, data_hora_inicio),
    -- Índice necessário para a FK composta de avaliacao
    unique (id_visualizacao, id_perfil, id_conteudo),
    foreign key (id_perfil) references perfil(id_perfil),
    foreign key (id_conteudo) references conteudo(id_conteudo)
);

-- 'Avalia' um perfil avalia cada conteúdo uma única vez, e só se o assistiu
create table avalia (
    id_perfil int not null,
    id_conteudo int not null,
    id_visualizacao int not null,
    nota int not null,
    comentario varchar(500) NULL, -- opcional por isso pode ser null
    primary key (id_perfil, id_conteudo),
    foreign key (id_visualizacao, id_perfil, id_conteudo)
        references visualiza(id_visualizacao, id_perfil, id_conteudo)
);


-- ============================================================
-- views usadas pelo conexao.c
-- o programa em c apenas consulta estas views (select * from view),
-- acrescentando where quando precisa filtrar (ex.: por id_conteudo).
-- cada view ja traz o seu proprio order by.
-- ============================================================

-- vw_conteudo: todos os campos de conteudo.
-- usada em listar_conteudos_bd() e, com where id_conteudo = ?,
-- em buscar_conteudo_id_bd().
create or replace view vw_conteudo as
select
    id_conteudo,
    titulo,
    descricao,
    ano_lancamento,
    duracao_minutos,
    classificacao_indicativa,
    tipo_conteudo,
    situacao
from conteudo
order by id_conteudo;

-- vw_conteudos_generos: cada conteudo com os nomes dos generos associados.
-- conteudo sem genero aparece com generos = null (left join).
-- usada em consulta_conteudos_generos().
create or replace view vw_conteudos_generos as
select
    c.id_conteudo,
    c.titulo,
    group_concat(g.nome separator ', ') as generos
from conteudo as c
left join conteudo_genero as cg on c.id_conteudo = cg.id_conteudo
left join genero as g on cg.id_genero = g.id_genero
group by c.id_conteudo, c.titulo
order by c.id_conteudo;

-- vw_quantidade_por_genero: quantos conteudos existem em cada genero.
-- usada em consulta_quantidade_por_genero().
create or replace view vw_quantidade_por_genero as
select
    g.nome,
    count(cg.id_conteudo) as quantidade
from genero as g
left join conteudo_genero as cg on g.id_genero = cg.id_genero
group by g.id_genero, g.nome
order by quantidade desc;

-- vw_conteudos_varios_generos: conteudos com pelo menos dois generos.
-- usada em consulta_conteudos_varios_generos().
create or replace view vw_conteudos_varios_generos as
select
    c.id_conteudo,
    c.titulo,
    count(cg.id_genero) as quantidade_generos
from conteudo as c
inner join conteudo_genero as cg on c.id_conteudo = cg.id_conteudo
group by c.id_conteudo, c.titulo
having count(cg.id_genero) >= 2
order by quantidade_generos desc;

create view vw_conteudos_ativos as
select *
from conteudo
where situacao = 'ativo';

create or replace view vw_conteudos_por_nome as
select
    id_conteudo,
    titulo,
    descricao,
    ano_lancamento,
    duracao_minutos,
    classificacao_indicativa,
    tipo_conteudo,
    situacao
from conteudo
where titulo like concat('%', ?, '%')
order by titulo;


-- ============================================================
-- 1. tad genero
-- ============================================================

-- genero_inserir(lista, g)
-- cadastra um genero. o id_genero e gerado automaticamente.
insert into genero (nome, descricao) values
('Drama', 'Narrativas focadas no desenvolvimento emocional, conflitos humanos e dilemas profundos.'),
('Suspense', 'Histórias marcadas por tensão psicológica, mistério e reviravoltas constantes.'),
('Crime', 'Tramas centradas em investigações policiais, assaltos, máfia e o submundo criminal.'),
('Ação', 'Produções dinâmicas com cenas intensas de combate, perseguições e adrenalina.'),
('Ficção Científica', 'Obras que exploram avanços tecnológicos, o espaço, o futuro e leis da física.'),
('Fantasia', 'Universos imaginários com magia, criaturas míticas e jornadas épicas.'),
('Terror', 'Histórias criadas para provocar medo, inquietação e horror psicológico ou sobrenatural.'),
('Animação', 'Obras produzidas com técnicas de ilustração e animação, abrangendo públicos diversos.'),
('Guerra', 'Narrativas situadas em conflitos armados, retratando seus impactos históricos e humanos.'),
('Mistério', 'Enredos construídos em torno de enigmas, segredos ocultos e investigação.');

-- genero_buscar_por_id(lista, id)
/* select *
from genero
where id_genero = 1;

-- genero_buscar_por_nome(lista, nome)
select *
from genero
where nome = 'acao';

-- genero_listar(lista)
select *
from genero
order by id_genero;

-- genero_atualizar_descricao(lista, id, nova_desc)
update genero
set descricao = 'historias com cenas de acao e aventura.'
where id_genero = 1;

-- genero_remover(lista, id)
-- so sera removido se nao estiver associado a nenhum conteudo.
delete from genero
where id_genero = 1; */


-- ============================================================
-- 2. TAD CONTEUDO
-- ============================================================

-- conteudo_cadastrar(lista, c)
-- O id_conteudo e gerado automaticamente.
-- A situacao inicial e 'ativo', conforme a regra do header.
insert into conteudo (
    titulo,
    descricao,
    ano_lancamento,
    duracao_minutos,
    classificacao_indicativa,
    tipo_conteudo,
    situacao
) values
(
    'Lupin',
    'Inspirado nas aventuras de Arsène Lupin, o habilidoso ladrão Assane Diop usa carisma e mestre dos disfarces para vingar seu pai de uma injustiça cometida por uma família rica.',
    2021,
    47,
    '16',
    'serie',
    'ativo'
),
(
    'O Irlandês',
    'Na velhice, o ex-caminhoneiro Frank Sheeran relembra sua trajetória como matador da máfia na Pensilvânia e seu envolvimento próximo com o desaparecimento do líder sindical Jimmy Hoffa.',
    2019,
    209,
    '16',
    'filme',
    'ativo'
),
(
    'The Witcher',
    'Geralt de Rívia, um solitário caçador de monstros mutante, tenta encontrar seu lugar em um mundo brutal onde as pessoas frequentemente se mostram mais perversas que as próprias feras.',
    2019,
    60,
    '18',
    'serie',
    'ativo'
),
(
    'O Problema dos 3 Corpos',
    'Uma decisão tomada por uma jovem cientista na China dos anos 1960 reverbera através do tempo e do espaço, obrigando um grupo de brilhantes pesquisadores atuais a enfrentar a maior ameaça da humanidade.',
    2024,
    55,
    '16',
    'serie',
    'ativo'
),
(
    'Breaking Bad',
    'Diagnosticado com câncer de pulmão terminal, um pacato professor de química do ensino médio passa a fabricar metanfetamina ao lado de um ex-aluno para garantir o futuro financeiro de sua família.',
    2008,
    49,
    '16',
    'serie',
    'ativo'
),
(
    'O Mentalista',
    'Com um talento extraordinário para observar comportamentos humanos, Patrick Jane atua como consultor policial na Califórnia enquanto busca capturar Red John, o assassino que destruiu sua família.',
    2008,
    43,
    '14',
    'serie',
    'ativo'
),
(
    'Túmulo dos Vagalumes',
    'Durante os bombardeios no *****ão no fim da Segunda Guerra Mundial, os irmãos Seita e Setsuko lutam diariamente pela sobrevivência, tentando manter a esperança e a inocência em meio à devastação.',
    1988,
    89,
    '12',
    'filme',
    'ativo'
),
(
    'A Bailarina',
    'Tomada pelo luto após a morte repentina de sua melhor amiga, uma ex-guarda-costas altamente treinada embarca em uma implacável jornada de vingança contra os responsáveis.',
    2023,
    93,
    '18',
    'filme',
    'ativo'
),
(
    'Death Note',
    'Um brilhante estudante japonês encontra um caderno sobrenatural capaz de matar qualquer pessoa cujo nome seja escrito nele, dando início a um intenso jogo intelectual contra um detetive genial.',
    2006,
    24,
    '16',
    'serie',
    'ativo'
),
(
    'O Iluminado',
    'Isolado com a esposa e o filho como zelador de inverno em um hotel nas montanhas do Colorado, um escritor começa a perder a sanidade sob a influência de forças sinistras que habitam o local.',
    1980,
    146,
    '16',
    'filme',
    'ativo'
);

-- conteudo_buscar_por_id(lista, id)
/* select *
from conteudo
where id_conteudo = 1;

-- conteudo_buscar_por_titulo(lista, titulo)
select *
from conteudo
where titulo = 'exemplo de filme'
limit 1;

-- conteudo_listar(lista)
-- lista conteudos ativos e inativos.
select *
from conteudo
order by id_conteudo;

-- conteudo_inativar(lista, id)
update conteudo
set situacao = 'inativo'
where id_conteudo = 1; 

-- conteudo_reativar(lista, id)
update conteudo
set situacao = 'ativo'
where id_conteudo = 1;  */

-- conteudo_adicionar_genero(lista, id_conteudo, id_genero)
-- a associacao e feita na tabela n:n.
-- os ids informados devem existir nas tabelas conteudo e genero.
insert into conteudo_genero (id_conteudo, id_genero) values
-- 1. Lupin (Crime, Suspense, Mistério)
(1, 3),
(1, 2),
(1, 10),

-- 2. O Irlandês (Crime, Drama)
(2, 3),
(2, 1),

-- 3. The Witcher (Fantasia, Ação, Drama)
(3, 6),
(3, 4),
(3, 1),

-- 4. O Problema dos 3 Corpos (Ficção Científica, Mistério, Drama)
(4, 5),
(4, 10),
(4, 1),

-- 5. Breaking Bad (Drama, Crime, Suspense)
(5, 1),
(5, 3),
(5, 2),

-- 6. O Mentalista (Crime, Mistério, Drama)
(6, 3),
(6, 10),
(6, 1),

-- 7. Túmulo dos Vagalumes (Animação, Drama, Guerra)
(7, 8),
(7, 1),
(7, 9),

-- 8. A Bailarina (Ação, Suspense, Crime)
(8, 4),
(8, 2),
(8, 3),

-- 9. Death Note (Animação, Suspense, Mistério)
(9, 8),
(9, 2),
(9, 10),

-- 10. O Iluminado (Terror, Suspense, Mistério)
(10, 7),
(10, 2),
(10, 10);

-- conteudo_listar_por_genero(lista, id_genero)
/* select c.*
from conteudo as c
inner join conteudo_genero as cg
    on cg.id_conteudo = c.id_conteudo
where cg.id_genero = 1
order by c.id_conteudo; */

