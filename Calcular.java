import  java.awt.*;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import javax.swing.*;

public class Calcular extends JFrame {
    JButton botonCalcular;
    JTextField horas, valorHoras, salario,valorTotal,result;

    public Calcular(){
        setLayout(new GridLayout(5,2));
        add(new JLabel("Horas laboradas"));
        horas = new JTextField(5);
        add(horas);
        add(new JLabel("Valor de la horas"));
        valorHoras = new JTextField(5);
        add(valorHoras);
        add(new JLabel("Salario:"));
        salario = new JTextField(5);
        add(new JLabel("Valor Total"));
        valorTotal = new JTextField(5);
        add(valorTotal);
         botonCalcular = new JButton("Calcular");
        add(botonCalcular);
        botonCalcular.addActionListener(new OyenteBoton());
        add(new JLabel("Resultado Final"));
        result = new JTextField(5);
        add(result);
        pack();
        setVisible(true);
        setDefaultCloseOperation(EXIT_ON_CLOSE);
    }

    public static void main(String arg[]){
        Calcular ventana = new Calcular();
    }

    class OyenteBoton implements ActionListener{
        public void actionPerformed(ActionEvent e){

        double numHoras = Double.parseDouble(horas.getText());
        double vHoras = Double.parseDouble(valorHoras.getText());
        double sal = Double.parseDouble(salario.getText());
       
        double smlv2 = 3501810; 
        double vlorTotal = numHoras * vHoras;
        double EPS = vlorTotal*0.004;
        double ARL =  vlorTotal*0.12;
        double AuxTransporte = 200000;

        double resultado;

        if (sal < smlv2) {
            resultado = vlorTotal - EPS - ARL + AuxTransporte; 
            
        }else{
            resultado = vlorTotal - EPS -ARL;
        }
        result.setText(String.valueOf(resultado));
        }
    }
}
