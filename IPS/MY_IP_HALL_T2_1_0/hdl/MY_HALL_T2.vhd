----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 18.11.2026 10:25:54
-- Design Name: 
-- Module Name: MY_HALL_T2 - Behavioral
-- Project Name: 
-- Target Devices: 
-- Tool Versions: 
-- Description: 
-- 
-- Dependencies: 
-- 
-- Revision:
-- Revision 0.01 - File Created
-- Additional Comments:
-- 
----------------------------------------------------------------------------------

library IEEE;
use IEEE.std_logic_1164.all;
use IEEE.numeric_std.all;
--use IEEE.std_logic_unsigned.all;

entity my_hall_t2 is
    port(
        clk: in std_logic;
        reset: in std_logic;
        hall_verde_filtro: in std_logic;
        hall_azul_filtro: in std_logic;
        rpm_medio: out std_logic_vector (31 downto 0);
        rpm_instant: out std_logic_vector (31 downto 0);
        sentido_sal: out std_logic;
        rpm_instant_sal: out std_logic_vector (31 downto 0)
    );
end my_hall_t2;

architecture Behavioral of my_hall_t2 is

component div_gen_hall IS
  PORT (
    aclk : IN STD_LOGIC;
    s_axis_divisor_tvalid : IN STD_LOGIC;
    s_axis_divisor_tdata : IN STD_LOGIC_VECTOR(31 DOWNTO 0);
    s_axis_dividend_tvalid : IN STD_LOGIC;
    s_axis_dividend_tdata : IN STD_LOGIC_VECTOR(31 DOWNTO 0);
    m_axis_dout_tvalid : OUT STD_LOGIC;
    m_axis_dout_tdata : OUT STD_LOGIC_VECTOR(63 DOWNTO 0)
  );
END component;

signal reloj_1MHz: integer range 0 to 100;

signal cont_us_hall: integer range 0 to 100_000;

type estado_nombre_hall is (START_HALL, PULSO_0_HALL, PULSO_1_HALL, SUMA_HALL, CALCULA_HALL_INST, DESPLAZA_HALL, CALC_MEDIA);
signal estado_hall: estado_nombre_hall;
signal rpm_instant_ent: integer range 0 to 100_000_000; -- 200;
signal rpm_medio_ent: integer range 0 to 100_000_000; -- 200;
signal rpm_0: integer range 0 to 100_000_000; -- 10000;
signal rpm_1: integer range 0 to 100_000_000; -- 10000;
signal rpm_2: integer range 0 to 100_000_000; -- 10000;
signal rpm_3: integer range 0 to 100_000_000; -- 10000;
signal rpm_4: integer range 0 to 100_000_000; -- 10000;
signal rpm_5: integer range 0 to 100_000_000; -- 10000;
signal rpm_6: integer range 0 to 100_000_000; -- 10000;
signal rpm_7: integer range 0 to 100_000_000; -- 10000;

constant NUMERADOR : unsigned(31 downto 0) := x"F4240000"; -- 65536*62500 = 4.096.000.000, en hexadecimal seria F4240000

type estado_nombre_sent is (START_SENT, SENT_0, SENT_1);
signal estado_sent: estado_nombre_sent;

signal divisor_tvalid: std_logic;
signal divisor: std_logic_vector(31 downto 0);
signal dividendo_tvalid: std_logic;
signal dividendo: std_logic_vector(31 downto 0);
signal resultado_tvalid: std_logic;
signal resultado: std_logic_vector(63 downto 0);

begin
div_gen_0_inst: div_gen_hall
  PORT MAP (
    aclk => clk,
    s_axis_divisor_tvalid => divisor_tvalid,
    s_axis_divisor_tdata => divisor,
    s_axis_dividend_tvalid => dividendo_tvalid,
    s_axis_dividend_tdata => dividendo,
    m_axis_dout_tvalid => resultado_tvalid,
    m_axis_dout_tdata => resultado
  );

--automata para medir en microsegundos la duracion de una vuelta del eje primario
process(clk, reset)
begin
if reset='1' then
    reloj_1MHz<=0;
elsif rising_edge(clk) then
    if reloj_1MHz=100-1 then
        reloj_1MHz<=0;
    else
        reloj_1MHz<=reloj_1MHz+1;
    end if;
end if;
end process;      

process(clk, reset)
begin
if clk='1' and clk'event then
    if reset='1' then  
        estado_hall<=START_HALL;
        cont_us_hall<=0;
        rpm_0<=0;
        rpm_1<=0;
        rpm_2<=0;
        rpm_3<=0;
        rpm_4<=0;
        rpm_5<=0;
        rpm_6<=0;
        rpm_7<=0;
        rpm_instant_ent<=0;
        rpm_medio_ent<=0;
        rpm_instant<="00000000000000000000000000000000";
        rpm_instant_sal<="00000000000000000000000000000000";
        rpm_medio<="00000000000000000000000000000000";
        divisor<="00000000000000000000000000000000";
        dividendo<="00000000000000000000000000000000";
        divisor_tvalid<='0';
        dividendo_tvalid<='0';
    else
        if reloj_1MHz=0 then
            case estado_hall is
                when START_HALL => cont_us_hall<=4;
                    estado_hall<=PULSO_0_HALL;
                    rpm_instant<=std_logic_vector(to_unsigned(rpm_instant_ent, 32));
                    rpm_instant_sal<=std_logic_vector(to_unsigned(rpm_instant_ent, 32));
                    rpm_medio<=std_logic_vector(to_unsigned(rpm_medio_ent, 32));
                when PULSO_0_HALL => cont_us_hall<=cont_us_hall+1;
                        if hall_verde_filtro='1' then
                            estado_hall<=PULSO_1_HALL;
                        end if;
                when PULSO_1_HALL => cont_us_hall<=cont_us_hall+1;
                        if hall_verde_filtro='0' then
                            estado_hall<=CALCULA_HALL_INST;
                            dividendo<=std_logic_vector(NUMERADOR);
                            divisor<=std_logic_vector(to_unsigned(cont_us_hall, 32));
                            dividendo_tvalid<='1';
                            divisor_tvalid<='1';
                        end if;
                when CALCULA_HALL_INST => cont_us_hall<=cont_us_hall;
                        -- rpm_instant_ent<=to_integer(NUMERADOR/to_unsigned(cont_us_hall, 64)); -- 62500/cont_us_hall; MULTIPLICARLO POR LA RESOLUCION QUE QUEREMOS. QUEREMOS 16 BITS PARA DECIMALES
                        if resultado_tvalid='1' then
                            if cont_us_hall >= 65535 then
                                rpm_instant_ent<=0;
                            else
                                rpm_instant_ent<=to_integer(unsigned(resultado(63 downto 32)));
                            end if;
                            divisor_tvalid <= '0';
                            dividendo_tvalid <= '0';
                            estado_hall<=DESPLAZA_HALL;
                        end if;
                when DESPLAZA_HALL => cont_us_hall<=cont_us_hall;
                    rpm_instant<=std_logic_vector(to_unsigned(rpm_instant_ent, 32));
                    rpm_instant_sal<=std_logic_vector(to_unsigned(rpm_instant_ent, 32));
                    rpm_0<=rpm_1;
                    rpm_1<=rpm_2;
                    rpm_2<=rpm_3;
                    rpm_3<=rpm_4;
                    rpm_4<=rpm_5;
                    rpm_5<=rpm_6;
                    rpm_6<=rpm_7;        
                    rpm_7<=rpm_instant_ent;
                    estado_hall<=CALC_MEDIA;
                when CALC_MEDIA => cont_us_hall<=cont_us_hall;
                    rpm_medio_ent<=(rpm_0+rpm_1+rpm_2+rpm_3+rpm_4+rpm_5+rpm_6+rpm_7)/8;
                    estado_hall<=START_HALL;                      
                when others => 
                    estado_hall<=START_HALL;
                    cont_us_hall<=0;
                    rpm_0<=0;
                    rpm_1<=0;
                    rpm_2<=0;
                    rpm_3<=0;
                    rpm_4<=0;
                    rpm_5<=0;
                    rpm_6<=0;
                    rpm_7<=0;
                    rpm_instant_ent<=0;
                    rpm_medio_ent<=0;
                    rpm_instant<="00000000000000000000000000000000";
                    rpm_instant_sal<="00000000000000000000000000000000";
                    rpm_medio<="00000000000000000000000000000000";
                    divisor<="00000000000000000000000000000000";
                    dividendo<="00000000000000000000000000000000";
                    divisor_tvalid<='0';
                    dividendo_tvalid<='0';
            end case;
        end if;
    end if;
end if;
end process;    

process(clk, reset)
begin
if reset='1' then
    estado_sent<=START_SENT;
    sentido_sal<='0';
elsif rising_edge(clk) then
    case estado_sent is
        when START_SENT =>
            if hall_verde_filtro='0' and hall_azul_filtro='1' then
                estado_sent<=SENT_0;
            elsif hall_verde_filtro='1' and hall_azul_filtro='0' then
                estado_sent<=SENT_1;
            end if;    
        when SENT_0 =>
            sentido_sal<='1';
            if hall_verde_filtro='0' and hall_azul_filtro='0' then
                estado_sent<=START_SENT;
            end if;    
        when SENT_1 => 
            sentido_sal<='0';
            if hall_verde_filtro='0' and hall_azul_filtro='0' then
                estado_sent<=START_SENT;
            end if;    
        when others =>
            sentido_sal<='0';
            estado_sent<=START_SENT;
    end case;
end if;
end process;

end Behavioral;