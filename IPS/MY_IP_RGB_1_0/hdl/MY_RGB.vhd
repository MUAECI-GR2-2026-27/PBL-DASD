----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 24.11.2026 18:00:17
-- Design Name: 
-- Module Name: MY_RGB - Behavioral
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
 
entity my_rgb is
    port(
        clk: in std_logic;
        reset: in std_logic;
        freq_pwm: in std_logic_vector (31 downto 0);
        duty_cycle_R: in std_logic_vector (31 downto 0);
        duty_cycle_G: in std_logic_vector (31 downto 0);
        duty_cycle_B: in std_logic_vector (31 downto 0);
        pwm_R: out std_logic;
        pwm_G: out std_logic;
        pwm_B: out std_logic;
        error_dc: out std_logic
    );
end my_rgb;

architecture Behavioral of my_rgb is
 
component div_gen_rgb IS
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
 
signal contador_base_R: integer range 0 to 10000000;
signal contador_base_G: integer range 0 to 10000000;
signal contador_base_B: integer range 0 to 10000000;
signal pwm_tope_R: integer range 0 to 10000000;
signal pwm_tope_G: integer range 0 to 10000000;
signal pwm_tope_B: integer range 0 to 10000000;
type estado_pwm_nombre is (START, DUTY_0, DUTY_NO_0, PWM_1, PWM_0);
signal estado_pwm_R: estado_pwm_nombre;
signal estado_pwm_G: estado_pwm_nombre;
signal estado_pwm_B: estado_pwm_nombre;
signal freq_pwm_entero: integer range 0 to 100000;
signal frecuencia_pwm_flancos: integer range 0 to 100000000;
signal duty_cycle_R_entero: integer range 0 to 100;
signal duty_cycle_G_entero: integer range 0 to 100;
signal duty_cycle_B_entero: integer range 0 to 100;

signal divisor_tvalid_0: std_logic;
signal divisor_0: std_logic_vector(31 downto 0);
signal dividendo_tvalid_0: std_logic;
signal dividendo_0: std_logic_vector(31 downto 0);
signal resultado_tvalid_0: std_logic;
signal resultado_0: std_logic_vector(63 downto 0);
signal divisor_tvalid_1: std_logic;
signal divisor_1: std_logic_vector(31 downto 0);
signal dividendo_tvalid_1: std_logic;
signal dividendo_1: std_logic_vector(31 downto 0);
signal resultado_tvalid_1: std_logic;
signal resultado_1: std_logic_vector(63 downto 0);
signal divisor_tvalid_2: std_logic;
signal divisor_2: std_logic_vector(31 downto 0);
signal dividendo_tvalid_2: std_logic;
signal dividendo_2: std_logic_vector(31 downto 0);
signal resultado_tvalid_2: std_logic;
signal resultado_2: std_logic_vector(63 downto 0);
signal divisor_tvalid_3: std_logic;
signal divisor_3: std_logic_vector(31 downto 0);
signal dividendo_tvalid_3: std_logic;
signal dividendo_3: std_logic_vector(31 downto 0);
signal resultado_tvalid_3: std_logic;
signal resultado_3: std_logic_vector(63 downto 0);
type estado_div_nombre is (DIV_START, DIV_ESPERA);
signal estado_div_0: estado_div_nombre;
signal estado_div_1: estado_div_nombre;
signal estado_div_2: estado_div_nombre;
signal estado_div_3: estado_div_nombre;

begin
div_gen_0_inst: div_gen_rgb
    PORT MAP (
        aclk => clk,
        s_axis_divisor_tvalid => divisor_tvalid_0,
        s_axis_divisor_tdata => divisor_0,
        s_axis_dividend_tvalid => dividendo_tvalid_0,
        s_axis_dividend_tdata => dividendo_0,
        m_axis_dout_tvalid => resultado_tvalid_0,
        m_axis_dout_tdata => resultado_0
    );
div_gen_1_inst: div_gen_rgb
    PORT MAP (
        aclk => clk,
        s_axis_divisor_tvalid => divisor_tvalid_1,
        s_axis_divisor_tdata => divisor_1,
        s_axis_dividend_tvalid => dividendo_tvalid_1,
        s_axis_dividend_tdata => dividendo_1,
        m_axis_dout_tvalid => resultado_tvalid_1,
        m_axis_dout_tdata => resultado_1
    );
div_gen_2_inst: div_gen_rgb
    PORT MAP (
        aclk => clk,
        s_axis_divisor_tvalid => divisor_tvalid_2,
        s_axis_divisor_tdata => divisor_2,
        s_axis_dividend_tvalid => dividendo_tvalid_2,
        s_axis_dividend_tdata => dividendo_2,
        m_axis_dout_tvalid => resultado_tvalid_2,
        m_axis_dout_tdata => resultado_2
    );
div_gen_3_inst: div_gen_rgb
    PORT MAP (
        aclk => clk,
        s_axis_divisor_tvalid => divisor_tvalid_3,
        s_axis_divisor_tdata => divisor_3,
        s_axis_dividend_tvalid => dividendo_tvalid_3,
        s_axis_dividend_tdata => dividendo_3,
        m_axis_dout_tvalid => resultado_tvalid_3,
        m_axis_dout_tdata => resultado_3
    );
 
freq_pwm_entero<=to_integer(unsigned(freq_pwm));
error_dc <= '1' when (unsigned(duty_cycle_R) > 100) or (unsigned(duty_cycle_G) > 100) or (unsigned(duty_cycle_B) > 100) else '0';

process(duty_cycle_R)
begin
    if unsigned(duty_cycle_R)>=0 and unsigned(duty_cycle_R)<=100 then
        duty_cycle_R_entero<=to_integer(unsigned(duty_cycle_R));
    else
        duty_cycle_R_entero<=0;
    end if;
end process;

process(duty_cycle_G)
begin
    if unsigned(duty_cycle_G)>=0 and unsigned(duty_cycle_G)<=100 then
        duty_cycle_G_entero<=to_integer(unsigned(duty_cycle_G));
    else
        duty_cycle_G_entero<=0;
    end if;
end process;

process(duty_cycle_B)
begin
    if unsigned(duty_cycle_B)>=0 and unsigned(duty_cycle_B)<=100 then
        duty_cycle_B_entero<=to_integer(unsigned(duty_cycle_B));
    else
        duty_cycle_B_entero<=0;
    end if;
end process;
 
-- frecuencia_pwm_flancos indica cuántos flancos del reloj del sistema hacen
-- falta para generar el periodo de PWM contando flancos 
-- frecuencia_pwm_flancos<=100000000/freq_pwm_entero;

process(clk)
begin
    if rising_edge(clk) then
        if reset = '1' then
            estado_div_0 <= DIV_START;
            divisor_tvalid_0 <= '0';
            dividendo_tvalid_0 <= '0';
        else
            case estado_div_0 is
                when DIV_START =>
                    if freq_pwm_entero = 0 then -- evita dividir entre 0
                        divisor_0 <= std_logic_vector(to_unsigned(1, 32));
                    else
                        divisor_0 <= std_logic_vector(to_unsigned(freq_pwm_entero, 32));
                    end if;
                    dividendo_0 <= std_logic_vector(to_unsigned(100000000, 32));
                    dividendo_tvalid_0 <= '1';
                    divisor_tvalid_0 <= '1';
                    estado_div_0 <= DIV_ESPERA;
                when DIV_ESPERA =>
                    if resultado_tvalid_0 = '1' then
                        frecuencia_pwm_flancos<=to_integer(unsigned(resultado_0(63 downto 32)));
                        dividendo_tvalid_0 <= '0';
                        divisor_tvalid_0 <= '0';
                        estado_div_0 <= DIV_START;
                    end if;
                when others =>
                    estado_div_0 <= DIV_START;
                    divisor_tvalid_0 <= '0';
                    dividendo_tvalid_0 <= '0';
            end case;
        end if;
    end if;
end process;

-- pwm_tope expresa en flancos cuántos flancos debe estar la salida a 1
-- pwm_tope_R<=100000000/freq_pwm_entero*duty_cycle_R_entero/100;
-- pwm_tope_G<=100000000/freq_pwm_entero*duty_cycle_G_entero/100;
-- pwm_tope_B<=100000000/freq_pwm_entero*duty_cycle_B_entero/100;

process(clk)
begin
    if rising_edge(clk) then
        if reset = '1' then
            estado_div_1 <= DIV_START;
            divisor_tvalid_1 <= '0';
            dividendo_tvalid_1 <= '0';
        else
            case estado_div_1 is
                when DIV_START =>
                    dividendo_1 <= std_logic_vector(to_unsigned(frecuencia_pwm_flancos * duty_cycle_R_entero, 32));
                    divisor_1 <= std_logic_vector(to_unsigned(100, 32));
                    dividendo_tvalid_1 <= '1';
                    divisor_tvalid_1 <= '1';
                    estado_div_1 <= DIV_ESPERA;
                when DIV_ESPERA =>
                    if resultado_tvalid_1 = '1' then
                        pwm_tope_R <= to_integer(unsigned(resultado_1(63 downto 32)));
                        dividendo_tvalid_1 <= '0';
                        divisor_tvalid_1 <= '0';
                        estado_div_1 <= DIV_START;
                    end if;
                when others =>
                    estado_div_1 <= DIV_START;
                    divisor_tvalid_1 <= '0';
                    dividendo_tvalid_1 <= '0';
            end case;
        end if;
    end if;
end process;

process(clk)
begin
    if rising_edge(clk) then
        if reset = '1' then
            estado_div_2 <= DIV_START;
            divisor_tvalid_2 <= '0';
            dividendo_tvalid_2 <= '0';
        else
            case estado_div_2 is
                when DIV_START =>
                    dividendo_2 <= std_logic_vector(to_unsigned(frecuencia_pwm_flancos * duty_cycle_G_entero, 32));
                    divisor_2 <= std_logic_vector(to_unsigned(100, 32));
                    dividendo_tvalid_2 <= '1';
                    divisor_tvalid_2 <= '1';
                    estado_div_2 <= DIV_ESPERA;
                when DIV_ESPERA =>
                    if resultado_tvalid_2 = '1' then
                        pwm_tope_G <= to_integer(unsigned(resultado_2(63 downto 32)));
                        dividendo_tvalid_2 <= '0';
                        divisor_tvalid_2 <= '0';
                        estado_div_2 <= DIV_START;
                    end if;
                when others =>
                    estado_div_2 <= DIV_START;
                    divisor_tvalid_2 <= '0';
                    dividendo_tvalid_2 <= '0';
            end case;
        end if;
    end if;
end process;

process(clk)
begin
    if rising_edge(clk) then
        if reset = '1' then
            estado_div_3 <= DIV_START;
            divisor_tvalid_3 <= '0';
            dividendo_tvalid_3 <= '0';
        else
            case estado_div_3 is
                when DIV_START =>
                    dividendo_3 <= std_logic_vector(to_unsigned(frecuencia_pwm_flancos * duty_cycle_B_entero, 32));
                    divisor_3 <= std_logic_vector(to_unsigned(100, 32));
                    dividendo_tvalid_3 <= '1';
                    divisor_tvalid_3 <= '1';
                    estado_div_3 <= DIV_ESPERA;
                when DIV_ESPERA =>
                    if resultado_tvalid_3 = '1' then
                        pwm_tope_B <= to_integer(unsigned(resultado_3(63 downto 32)));
                        dividendo_tvalid_3 <= '0';
                        divisor_tvalid_3 <= '0';
                        estado_div_3 <= DIV_START;
                    end if;
                when others =>
                    estado_div_3 <= DIV_START;
                    divisor_tvalid_3 <= '0';
                    dividendo_tvalid_3 <= '0';
            end case;
        end if;
    end if;
end process;

process(clk, reset)
begin
    if reset='1' then
        estado_pwm_R<=START;
    elsif clk='1' and clk'event then
        case estado_pwm_R is
        --estado reset
        when START =>   contador_base_R<=0;
                        if  duty_cycle_R_entero=0 then
                            estado_pwm_R<=DUTY_0;
                        else
                            estado_pwm_R<=DUTY_NO_0;
                        end if;
        --estado de comienzo pero duty_cycle es 0%, o sea pwm inactivo todo el rato
        when DUTY_0 =>  contador_base_R<=1;
                        estado_pwm_R<=PWM_0;
        --estado que comienza con el pwm a 1
        when DUTY_NO_0 =>  contador_base_R<=1;
                           estado_pwm_R<=PWM_1;
        --estado que rellena los 0 hasta el final
        when PWM_0 =>   contador_base_R<=contador_base_R+1;
                        if  contador_base_R<frecuencia_pwm_flancos then
                            estado_pwm_R<=PWM_0;
                        else
                            if  duty_cycle_R_entero=0 then
                                estado_pwm_R<=DUTY_0;
                            else
                                estado_pwm_R<=DUTY_NO_0;
                            end if;
                        end if;
        --estado que desarrolla el pwm a 1
        when PWM_1 =>   contador_base_R<=contador_base_R+1;
                        if  contador_base_R>=pwm_tope_R then
                            if  duty_cycle_R_entero=100 then
                                estado_pwm_R<=DUTY_NO_0;
                            else
                                estado_pwm_R<=PWM_0;
                            end if;
                        else
                            estado_pwm_R<=PWM_1;
                        end if;
        when others =>  estado_pwm_R<=START;
                        contador_base_R<=0;
        end case;
    end if;
end process;
 
process(estado_pwm_R)
begin
    case estado_pwm_R is
        when START => pwm_R<='0';
        when DUTY_0 => pwm_R<='0';
        when DUTY_NO_0 => pwm_R<='1';
        when PWM_0 => pwm_R<='0';
        when PWM_1 => pwm_R<='1';
        when others => pwm_R<='0';
    end case;
end process;

process(clk, reset)
begin
    if reset='1' then
        estado_pwm_G<=START;
    elsif clk='1' and clk'event then
        case estado_pwm_G is
        --estado reset
        when START =>   contador_base_G<=0;
                        if  duty_cycle_G_entero=0 then
                            estado_pwm_G<=DUTY_0;
                        else
                            estado_pwm_G<=DUTY_NO_0;
                        end if;
        --estado de comienzo pero duty_cycle es 0%, o sea pwm inactivo todo el rato
        when DUTY_0 =>  contador_base_G<=1;
                        estado_pwm_G<=PWM_0;
        --estado que comienza con el pwm a 1
        when DUTY_NO_0 =>  contador_base_G<=1;
                           estado_pwm_G<=PWM_1;
        --estado que rellena los 0 hasta el final
        when PWM_0 =>   contador_base_G<=contador_base_G+1;
                        if  contador_base_G<frecuencia_pwm_flancos then
                            estado_pwm_G<=PWM_0;
                        else
                            if  duty_cycle_G_entero=0 then
                                estado_pwm_G<=DUTY_0;
                            else
                                estado_pwm_G<=DUTY_NO_0;
                            end if;
                        end if;
        --estado que desarrolla el pwm a 1
        when PWM_1 =>   contador_base_G<=contador_base_G+1;
                        if  contador_base_G>=pwm_tope_G then
                            if  duty_cycle_G_entero=100 then
                                estado_pwm_G<=DUTY_NO_0;
                            else
                                estado_pwm_G<=PWM_0;
                            end if;
                        else
                            estado_pwm_G<=PWM_1;
                        end if;
        when others =>  estado_pwm_G<=START;
                        contador_base_G<=0;
        end case;
    end if;
end process;
 
process(estado_pwm_G)
begin
    case estado_pwm_G is
        when START => pwm_G<='0';
        when DUTY_0 => pwm_G<='0';
        when DUTY_NO_0 => pwm_G<='1';
        when PWM_0 => pwm_G<='0';
        when PWM_1 => pwm_G<='1';
        when others => pwm_G<='0';
    end case;
end process;

process(clk, reset)
begin
    if reset='1' then
        estado_pwm_B<=START;
    elsif clk='1' and clk'event then
        case estado_pwm_B is
        --estado reset
        when START =>   contador_base_B<=0;
                        if  duty_cycle_B_entero=0 then
                            estado_pwm_B<=DUTY_0;
                        else
                            estado_pwm_B<=DUTY_NO_0;
                        end if;
        --estado de comienzo pero duty_cycle es 0%, o sea pwm inactivo todo el rato
        when DUTY_0 =>  contador_base_B<=1;
                        estado_pwm_B<=PWM_0;
        --estado que comienza con el pwm a 1
        when DUTY_NO_0 =>  contador_base_B<=1;
                           estado_pwm_B<=PWM_1;
        --estado que rellena los 0 hasta el final
        when PWM_0 =>   contador_base_B<=contador_base_B+1;
                        if  contador_base_B<frecuencia_pwm_flancos then
                            estado_pwm_B<=PWM_0;
                        else
                            if  duty_cycle_B_entero=0 then
                                estado_pwm_B<=DUTY_0;
                            else
                                estado_pwm_B<=DUTY_NO_0;
                            end if;
                        end if;
        --estado que desarrolla el pwm a 1
        when PWM_1 =>   contador_base_B<=contador_base_B+1;
                        if  contador_base_B>=pwm_tope_B then
                            if  duty_cycle_B_entero=100 then
                                estado_pwm_B<=DUTY_NO_0;
                            else
                                estado_pwm_B<=PWM_0;
                            end if;
                        else
                            estado_pwm_B<=PWM_1;
                        end if;
        when others =>  estado_pwm_B<=START;
                        contador_base_B<=0;
        end case;
    end if;
end process;
 
process(estado_pwm_B)
begin
    case estado_pwm_B is
        when START => pwm_B<='0';
        when DUTY_0 => pwm_B<='0';
        when DUTY_NO_0 => pwm_B<='1';
        when PWM_0 => pwm_B<='0';
        when PWM_1 => pwm_B<='1';
        when others => pwm_B<='0';
    end case;
end process;
 
end Behavioral;