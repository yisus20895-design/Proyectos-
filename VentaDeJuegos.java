import javax.swing.*;

import java.awt.*;

import java.awt.event.*;



public class VentaDeJuegos extends JFrame implements ActionListener {



    // Etiquetas

    JLabel lblJuego, lblCantidad, lblPrecio, lblDescuento;


    // Campos de texto

    JTextField txtJuego, txtCantidad, txtPrecio, txtDescuento;



    // Botones

    JButton btnGuardar, btnMostrar;



    // Área de texto

    JTextArea area;

    JScrollPane scroll;



    // Matriz para almacenar empleados

    String datos[][] = new String[100][8];



    int fila = 0;



    public VentaDeJuegos() {



        setTitle("Tienda de Juegos");

        setSize(1000, 600);

        setLocationRelativeTo(null);

        setDefaultCloseOperation(EXIT_ON_CLOSE);



        // Layout principal

        setLayout(new BorderLayout());



        // Panel superior

        JPanel panelDatos = new JPanel();

        panelDatos.setLayout(new GridLayout(5, 2, 5, 5));



        lblJuego = new JLabel("Nombre del Juego:");

        txtJuego = new JTextField();



        lblCantidad = new JLabel("Copias del juego:");

        txtCantidad = new JTextField();



        lblPrecio = new JLabel("Precio del juego: ");

        txtPrecio = new JTextField();



        lblDescuento = new JLabel("Descuento:");

        txtDescuento = new JTextField();



        btnGuardar = new JButton("Guardar Venta");

        btnMostrar = new JButton("Mostrar Ventas");



        panelDatos.add(lblJuego);

        panelDatos.add(txtJuego);



        panelDatos.add(lblCantidad);

        panelDatos.add(txtCantidad);



        panelDatos.add(lblPrecio);

        panelDatos.add(txtPrecio);



        panelDatos.add(lblDescuento);

        panelDatos.add(txtDescuento);



        panelDatos.add(btnGuardar);

        panelDatos.add(btnMostrar);



        // Área de resultados

        area = new JTextArea();



        area.setEditable(false);

        area.setFont(new Font("Monospaced", Font.PLAIN, 13));



        scroll = new JScrollPane(area);



        // Agregar componentes al JFrame

        add(panelDatos, BorderLayout.NORTH);

        add(scroll, BorderLayout.CENTER);



        // Eventos

        btnGuardar.addActionListener(this);

        btnMostrar.addActionListener(this);



        setVisible(true);

    }



    @Override

    public void actionPerformed(ActionEvent e) {



        if (e.getSource() == btnGuardar) {



            try {



                String Juego = txtJuego.getText();



                double cantidad =

                        Double.parseDouble(txtCantidad.getText());



                double Precio =

                        Double.parseDouble(txtPrecio.getText());



                double Descuento =

                        Double.parseDouble(txtDescuento.getText());



                // Cálculos

                double total = cantidad * Precio;



                double iva = total * 0.19;



                double descuentoJuego = total * (Descuento/100);



                double TotalPagar = total + iva - descuentoJuego;


                // Guardar en matriz

                datos[fila][0] = Juego;

                datos[fila][1] = String.format("%.0f", cantidad);

                datos[fila][2] = String.format("%.2f", Precio);

                datos[fila][3] = String.format("%.2f", total);

                datos[fila][4] = String.format("%.2f", iva);

                datos[fila][5] = String.format("%.2f", descuentoJuego);

                datos[fila][6] = String.format("%.2f", TotalPagar);




                fila++;



                JOptionPane.showMessageDialog(

                        this,

                        "Venta guardada correctamente");



                // Limpiar campos

                txtJuego.setText("");

                txtCantidad.setText("");

                txtPrecio.setText("");

                txtDescuento.setText("");    

                txtJuego.requestFocus();



            } catch (Exception ex) {



                JOptionPane.showMessageDialog(

                        this,

                        "Verifique los datos ingresados",

                        "Error",

                        JOptionPane.ERROR_MESSAGE);

            }

        }



        if (e.getSource() == btnMostrar) {



            area.setText("");



            area.append(

            "----------------------------------------------*******-------------------------------------------------------\n");



            area.append(

            String.format("%-20s %-8s %-12s %-15s %-12s %-12s %-12s\n",

                    "Juego",

                    "Cantidad",

                    "Precio",

                    "Subtotal",

                    "IVA",

                    "Descuento",

                    "TOTAL PAGAR"));



            area.append(

            "--------------------------------------------------------------------------------------------------------------\n");



            for (int i = 0; i < fila; i++) {



                area.append(

                String.format("%-20s %-10s %-12s %-15s %-12s %-15s %-15s\n",

                        datos[i][0],

                        datos[i][1],

                        datos[i][2],

                        datos[i][3],

                        datos[i][4],

                        datos[i][5],

                        datos[i][6]));

            }



            area.append(

            "--------------------------------------------------------------------------------------------------------------\n");



            area.append("\nTotal de Ventas registradas: " + fila);

        }

    }



    public static void main(String[] args) {



        new VentaDeJuegos();

    }

}
