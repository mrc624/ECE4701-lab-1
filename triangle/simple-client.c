#define SAMPLING_FREQ 48000.0f
#define AMPLITUDE_V 1.0f    
#define MAX_V (AMPLITUDE_V)   
#define MIN_V (-AMPLITUDE_V) 

#define SAMPLES_PER_PERIOD(freq) (SAMPLING_FREQ / (freq)) 
#define SAMPLES_PER_HALF_PERIOD(freq) ((SAMPLES_PER_PERIOD(freq)) / 2.0f) 
#define INCREMENT(freq) ((MAX_V - MIN_V) / (SAMPLES_PER_HALF_PERIOD(freq))) 
#define JACK_ADJUST(x) (((x) / AMPLITUDE_V) * 2.5f)

#include <errno.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <jack/jack.h>

jack_port_t *output_port_left;
jack_port_t *output_port_right;
jack_client_t *client;

void jack_shutdown(void *arg){
    exit(1);
}

float triangle1_val = MIN_V;
int direction1 = 1; // 1 = up, -1 = down
float triangle2_val = MIN_V;
int direction2 = 1; // 1 = up, -1 = down

float Generate_Triangle_1khz()
{
  triangle1_val += direction1 * INCREMENT(1000.0f);

  if (triangle1_val >= MAX_V) 
  {
    triangle1_val = MAX_V; 
    direction1 = -1;
  }
  if (triangle1_val <= MIN_V)
  {
    triangle1_val = MIN_V; 
    direction1 = 1;
  }
  return triangle1_val;
}

float Generate_Triangle_2khz()
{
  triangle2_val += direction2 * INCREMENT(2000.0f);

  if (triangle2_val >= MAX_V) 
  {
    triangle2_val = MAX_V; 
    direction2 = -1;
  }
  if (triangle2_val <= MIN_V)
  {
    triangle2_val = MIN_V; 
    direction2 = 1;
  }
  return triangle2_val;
}

int Fill_Wave(jack_nframes_t nframes, void *arg)
{
  jack_default_audio_sample_t *out_left = jack_port_get_buffer(output_port_left, nframes);
  jack_default_audio_sample_t *out_right = jack_port_get_buffer(output_port_right, nframes);

  for (jack_nframes_t i = 0; i < nframes; i++) {
    out_left[i] = JACK_ADJUST(Generate_Triangle_1khz());
    out_right[i] = JACK_ADJUST(Generate_Triangle_2khz());
  }

  return 0;
}

int main (int argc, char *argv[]) {
  const char **ports;
  const char *client_name = "simple";
  const char *server_name = NULL;
  jack_options_t options = JackNullOption;
  jack_status_t status;

  client = jack_client_open (client_name, options, &status, server_name);
  if (client == NULL) {
    fprintf (stderr, "jack_client_open() failed, status = 0x%2.0x\n", status);
    if (status & JackServerFailed) {
      fprintf (stderr, "Unable to connect to JACK server\n");
    }
    exit (1);
  }
  if (status & JackServerStarted) {
    fprintf (stderr, "JACK server started\n");
  }
  if (status & JackNameNotUnique) {
    client_name = jack_get_client_name(client);
    fprintf (stderr, "unique name `%s' assigned\n", client_name);
  }

  jack_set_process_callback (client, Fill_Wave, 0);
  jack_on_shutdown (client, jack_shutdown, 0);

  printf ("engine sample rate: %" PRIu32 "\n", jack_get_sample_rate (client));

  output_port_left = jack_port_register (client, "output_left",
                                    JACK_DEFAULT_AUDIO_TYPE,
                                    JackPortIsOutput, 0);

  output_port_right = jack_port_register (client, "output_right",
                                    JACK_DEFAULT_AUDIO_TYPE,
                                    JackPortIsOutput, 0);

  if ((output_port_left == NULL) || (output_port_right == NULL)) {
    fprintf(stderr, "no more JACK ports available\n");
    exit (1);
  }

  if (jack_activate (client)) {
    fprintf (stderr, "cannot activate client");
    exit (1);
  }

  while (1)
    sleep(10);

  jack_client_close (client);
  exit (0);
}