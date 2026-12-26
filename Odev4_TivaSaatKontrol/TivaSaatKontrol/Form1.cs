using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Data;
using System.Drawing;
using System.IO.Ports;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace TivaSaatKontrol
{
    public partial class Form1 : Form
    {
        public Form1()
        {
            InitializeComponent();
        }

        private void button1_Click(object sender, EventArgs e)
        {
            try
            {
                if (!serialPort1.IsOpen)
                    serialPort1.Open();

                string guncelSaat = DateTime.Now.ToString("HH:mm:ss");
                textBox1.Text = guncelSaat;
                serialPort1.Write("#" + guncelSaat);
            }
            catch (Exception ex)
            {
                MessageBox.Show("Port hatası: " + ex.Message);
            }
        }

        private void textBox1_TextChanged(object sender, EventArgs e)
        {

        }

        private void textBox2_TextChanged(object sender, EventArgs e)
        {

        }

        private void button2_Click(object sender, EventArgs e)
        {
            try
            {
                if (!serialPort1.IsOpen)
                    serialPort1.Open();

                serialPort1.Write("*" + textBox2.Text + "\n");
            }
            catch (Exception ex)
            {
                MessageBox.Show("Port hatası: " + ex.Message);
            }
        }

        private void label2_Click(object sender, EventArgs e)
        {

        }

        private void serialPort1_DataReceived(object sender, SerialDataReceivedEventArgs e)
        {
            try
            {
                string gelen = serialPort1.ReadLine().Trim(); // Örn: "14:35:09;07"
                string[] parcalar = gelen.Split(';');

                if (parcalar.Length == 2)
                {
                    string tivaSaati = parcalar[0];
                    int adc4Bit = int.Parse(parcalar[1]);
                    string adcIkilik = Convert.ToString(adc4Bit, 2).PadLeft(4, '0');

                    this.Invoke(new Action(() =>
                    {
                        labelSaat.Text = "Tiva Saat: " + tivaSaati;
                        labelAdc.Text = $"ADC (4-bit): {adc4Bit}  ({adcIkilik})";
                    }));
                }
            }
            catch
            {
                // Yarım gelen ilk paketi yoksay
            }
        }

        private void Form1_Load(object sender, EventArgs e)
        {
            try
            {
                if (!serialPort1.IsOpen)
                    serialPort1.Open();
            }
            catch (Exception ex)
            {
                MessageBox.Show("Port açılamadı: " + ex.Message);
            }
        }
    }
}
