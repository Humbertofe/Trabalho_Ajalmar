insert into tipo_pet(codigo, descricao) values(71, 'Coelho');
insert into pessoa(codigo, nome, data_nascimento) values(81, 'Iara Luz', '17/06/2001');
insert into pet(codigo, nome, codigo_pes, codigo_tipo) values(91, 'Pipoca', 81, 71);
insert into pet(codigo, nome, codigo_pes, codigo_tipo) values(92, 'Amora', 81, 71);
select * from pessoa where codigo = 81;
select * from pet where codigo_pes = 81 order by nome;
