----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 18.11.2026 11:26:15
-- Design Name: 
-- Module Name: MY_DC_MOTOR - Behavioral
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
 
entity my_dc_control is
    port(
        clk: in std_logic;
        reset: in std_logic;
        direccion: in std_logic;
        duty_cycle: in std_logic_vector (31 downto 0);
        freq_pwm: in std_logic_vector (16 downto 0);
        pwm_dc_motor: out std_logic_vector (1 downto 0);
        error_dc: out std_logic;
        duty_cycle_sal: out std_logic_vector(31 downto 0)
    );
end my_dc_control;
 
architecture Behavioral of my_dc_control is
 
component div_gen_motor IS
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
 
signal pwm: std_logic;
signal selector: std_logic_vector (3 downto 0);
--signal duty_cycle: integer range 0 to 100;
 
signal contador_base: integer range 0 to 10000000;
signal pwm_tope: integer range 0 to 10000000;
type estado_pwm_nombre is (START, DUTY_0, DUTY_NO_0, PWM_1, PWM_0);
signal estado_pwm: estado_pwm_nombre;
signal freq_pwm_entero: integer range 0 to 100000;
signal frecuencia_pwm_flancos: integer range 0 to 100000000;
signal duty_cycle_entero: integer range 0 to 100;

signal divisor_tvalid: std_logic;
signal divisor: std_logic_vector(31 downto 0);
signal dividendo_tvalid: std_logic;
signal dividendo: std_logic_vector(31 downto 0);
signal resultado_tvalid: std_logic;
signal resultado: std_logic_vector(63 downto 0);
type estado_div_nombre is (DIV_START, DIV1_ESPERA, DIV2_ESPERA);
signal estado_div: estado_div_nombre;

begin
div_gen_0_inst: div_gen_motor
  PORT MAP (
    aclk => clk,
    s_axis_divisor_tvalid => divisor_tvalid,
    s_axis_divisor_tdata => divisor,
    s_axis_dividend_tvalid => dividendo_tvalid,
    s_axis_dividend_tdata => dividendo,
    m_axis_dout_tvalid => resultado_tvalid,
    m_axis_dout_tdata => resultado
  );

duty_cycle_sal<=duty_cycle;

process(direccion, pwm)
begin
if direccion='0' then
	pwm_dc_motor(0)<=pwm;
	pwm_dc_motor(1)<='0';
else
	pwm_dc_motor(1)<=pwm;
	pwm_dc_motor(0)<='0';
end if;
end process;

freq_pwm_entero<=to_integer(unsigned(freq_pwm));
 
process(duty_cycle)
begin
if unsigned(duty_cycle)>=0 and unsigned(duty_cycle)<=100 then
    duty_cycle_entero<=to_integer(unsigned(duty_cycle));
	error_dc<='0';
else
	duty_cycle_entero<=0;
	error_dc<='1';
end if;
end process;

-- frecuencia_pwm_flancos indica cuántos flancos del reloj del sistema hacen
-- falta para generar el periodo de PWM contando flancos 
-- frecuencia_pwm_flancos<=100000000/freq_pwm_entero;

-- pwm_tope expresa en flancos cuántos flancos debe estar la salida a 1
-- pwm_tope<=100000000/freq_pwm_entero*duty_cycle_entero/100;
process(clk)
begin
if rising_edge(clk) then
    -- por defecto, los tvalid son pulsos de un ciclo
    divisor_tvalid   <= '0';
    dividendo_tvalid <= '0';
    if reset = '1' then
        estado_div <= DIV_START;
    else
        case estado_div is
            when DIV_START =>
                -- Division 1: 100000000 / freq_pwm_entero
                if freq_pwm_entero = 0 then -- evita dividir entre 0
                    divisor <= std_logic_vector(to_unsigned(1, 32));
                else
                    divisor <= std_logic_vector(to_unsigned(freq_pwm_entero, 32));
                end if;
                dividendo <= std_logic_vector(to_unsigned(100000000, 32));
                dividendo_tvalid <= '1';
                divisor_tvalid <= '1';
                estado_div <= DIV1_ESPERA;
            when DIV1_ESPERA =>
                if resultado_tvalid = '1' then
                    frecuencia_pwm_flancos<=to_integer(unsigned(resultado(63 downto 32)));
                    -- Division 2: (flancos * duty) / 100
                    dividendo <= std_logic_vector(to_unsigned(to_integer(unsigned(resultado(63 downto 32))) * duty_cycle_entero, 32));
                    divisor <= std_logic_vector(to_unsigned(100, 32));
                    dividendo_tvalid <= '1';
                    divisor_tvalid <= '1';
                    estado_div <= DIV2_ESPERA;
                end if;
            when DIV2_ESPERA =>
                if resultado_tvalid = '1' then
                    pwm_tope <= to_integer(unsigned(resultado(63 downto 32)));
                    estado_div <= DIV_START; -- recalcula continuamente
                end if;
        end case;
    end if;
end if;
end process;

process(clk, reset)
begin
if reset='1' then
	estado_pwm<=START;
elsif clk='1' and clk'event then
	case estado_pwm is
	--estado reset
	when START =>   contador_base<=0;
                	if  duty_cycle_entero=0 then
                        estado_pwm<=DUTY_0;
                	else
                        estado_pwm<=DUTY_NO_0;
                	end if;
	--estado de comienzo pero duty_cycle es 0%, o sea pwm inactivo todo el rato
	when DUTY_0 =>  contador_base<=1;
                	estado_pwm<=PWM_0;
	--estado que comienza con el pwm a 1
	when DUTY_NO_0 =>  contador_base<=1;
                	   estado_pwm<=PWM_1;
	--estado que rellena los 0 hasta el final
	when PWM_0 =>   contador_base<=contador_base+1;
                	if  contador_base<frecuencia_pwm_flancos then
                        estado_pwm<=PWM_0;
                	else
                    	if  duty_cycle_entero=0 then
                        	estado_pwm<=DUTY_0;
                    	else
                            estado_pwm<=DUTY_NO_0;
                    	end if;
                	end if;
	--estado que desarrolla el pwm a 1
	when PWM_1 =>   contador_base<=contador_base+1;
                	if  contador_base>=pwm_tope then
                    	if  duty_cycle_entero=100 then
                            estado_pwm<=DUTY_NO_0;
                    	else
                            estado_pwm<=PWM_0;
                    	end if;
                	else
                        estado_pwm<=PWM_1;
                	end if;
	when others =>  estado_pwm<=START;
                	contador_base<=0;
	end case;
end if;
end process;
 
process(estado_pwm)
begin
case estado_pwm is
	when START => pwm<='0';
	when DUTY_0 => pwm<='0';
	when DUTY_NO_0 => pwm<='1';
	when PWM_0 => pwm<='0';
	when PWM_1 => pwm<='1';
	when others => pwm<='0';
end case;
end process;
 
end Behavioral;